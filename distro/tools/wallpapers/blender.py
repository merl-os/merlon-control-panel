"""What the scenes share: materials, lights, camera, solid shapes, the logo and the render, on top of Blender."""

import math

import bpy
from mathutils import Vector
from shapely.geometry import Polygon

XZ = (math.pi / 2, 0, 0)  # rotation of a flat drawing that stands up


def color(value, alpha=1.0):
    """#rrggbb in the linear values that Blender works with."""

    def linear(c):
        return c / 12.92 if c <= 0.04045 else ((c + 0.055) / 1.055) ** 2.4

    value = value.lstrip("#")
    return tuple(linear(int(value[i : i + 2], 16) / 255) for i in (0, 2, 4)) + (alpha,)


def blend(a, b, t):
    return tuple(x + (y - x) * t for x, y in zip(a, b))


def ramp(stops, t):
    """The colour at t of a gradient given as [(position, #rrggbb), …]."""
    t = min(max(t, 0), 1)
    for (start, first), (end, last) in zip(stops, stops[1:]):
        if t <= end:
            return blend(color(first), color(last), (t - start) / (end - start))
    return color(stops[-1][1])


def reset():
    bpy.ops.wm.read_factory_settings(use_empty=True)
    scene = bpy.context.scene
    scene.render.engine = "CYCLES"
    scene.world = bpy.data.worlds.new("world")


def link(item):
    bpy.context.scene.collection.objects.link(item)
    return item


# --- Shader nodes -------------------------------------------------------------------------


class Nodes:
    """Shorthand to build a node tree: inputs are values or the outputs of other nodes."""

    def __init__(self, owner):
        owner.use_nodes = True
        self.tree = owner.node_tree
        self.principled = self.tree.nodes.get("Principled BSDF")
        self.output = self.tree.nodes.get("Material Output")

    def set(self, node, **inputs):
        """Inputs by name (Base_Color) or by number (_0)."""
        for name, value in inputs.items():
            socket = node.inputs[int(name[1:]) if name[0] == "_" else name.replace("_", " ")]
            if isinstance(value, bpy.types.NodeSocket):
                self.tree.links.new(value, socket)
            else:
                socket.default_value = color(value) if isinstance(value, str) else value
        return node

    def add(self, kind, settings=None, **inputs):
        node = self.tree.nodes.new("ShaderNode" + kind)
        for name, value in (settings or {}).items():
            setattr(node, name, value)
        return self.set(node, **inputs)

    def math(self, operation, *values):
        return self.add("Math", {"operation": operation}, **{f"_{i}": v for i, v in enumerate(values)}).outputs[0]

    def smooth(self, value, start, end, low=0.0, high=1.0):
        return self.add("MapRange", {"interpolation_type": "SMOOTHSTEP"}, _0=value, _1=start, _2=end, _3=low, _4=high).outputs[0]

    def linear(self, value, start, end):
        return self.add("MapRange", _0=value, _1=start, _2=end).outputs[0]

    def gradient(self, value, stops, interpolation="LINEAR"):
        node = self.add("ValToRGB", _0=value)
        node.color_ramp.interpolation = interpolation
        elements = node.color_ramp.elements
        while len(elements) < len(stops):
            elements.new(0.5)
        for element, (position, value) in zip(elements, stops):
            element.position = position
            element.color = color(value)
        return node.outputs[0]

    def mix(self, factor, a, b):
        return self.add("Mix", {"data_type": "RGBA"}, _0=factor, _6=a, _7=b).outputs[2]

    def separate(self, vector):
        return self.add("SeparateXYZ", _0=vector).outputs

    def coordinates(self, kind="Object"):
        return self.add("TexCoord").outputs[kind]

    def stretched(self, scale, rotation=(0, 0, 0)):
        return self.add("Mapping", Vector=self.coordinates(), Scale=scale, Rotation=rotation).outputs[0]

    def noise(self, scale, detail, vector=None):
        vector = vector or self.coordinates()
        return self.add("TexNoise", Vector=vector, Scale=scale, Detail=detail).outputs[0]

    def bump(self, height, strength, distance, invert=False):
        node = self.add("Bump", {"invert": invert}, Height=height, Strength=strength, Distance=distance)
        self.set(self.principled, Normal=node.outputs[0])

    def cover(self, factor, shader):
        """Puts another shader over the material, as much as factor says."""
        node = self.add("MixShader", _0=factor, _1=self.principled.outputs[0], _2=shader.outputs[0])
        self.set(self.output, _0=node.outputs[0])


def material(base="#ffffff", roughness=0.5, **inputs):
    result = bpy.data.materials.new("material")
    nodes = Nodes(result)
    nodes.set(nodes.principled, Base_Color=base, Roughness=roughness, **inputs)
    return result


def emissive(value, strength):
    return material("#000000", Emission_Color=value, Emission_Strength=strength)


def painted(roughness, **inputs):
    """A material that takes the colour given to each face with paint()."""
    result = material("#ffffff", roughness, **inputs)
    nodes = Nodes(result)
    nodes.set(nodes.principled, Base_Color=nodes.add("VertexColor", {"layer_name": "color"}).outputs[0])
    return result


def paint(item, colors):
    """One colour for each face."""
    layer = item.data.color_attributes.new("color", "FLOAT_COLOR", "CORNER")
    for face, value in zip(item.data.polygons, colors):
        for corner in face.loop_indices:
            layer.data[corner].color = value


# --- Light and camera ---------------------------------------------------------------------


def world(top, bottom, strength, sky=None, span=1.0, in_reflections=False):
    """Light from all around, that changes with the height. sky is what the camera sees instead."""
    nodes = Nodes(bpy.context.scene.world)
    nodes.tree.nodes.clear()
    height = nodes.smooth(nodes.separate(nodes.coordinates("Generated"))[2], 0, span)
    light = nodes.add("Background", _0=nodes.gradient(height, [(0, bottom), (1, top)], "EASE"), _1=strength)
    if sky:
        ray = nodes.add("LightPath").outputs
        seen = ray["Is Camera Ray"]
        if in_reflections:
            seen = nodes.math("MAXIMUM", seen, ray["Is Glossy Ray"])
        picture = nodes.add("Background", _0=nodes.gradient(height, sky, "EASE"), _1=1.0)
        light = nodes.add("MixShader", _0=seen, _1=light.outputs[0], _2=picture.outputs[0])
    nodes.add("OutputWorld", _0=light.outputs[0])


def aim(item, direction):
    item.rotation_euler = Vector(direction).to_track_quat("-Z", "Y").to_euler()
    return item


def area(location, target, size, power, tint, height=None, reflected=True):
    """A rectangle of light; reflected is whether shiny things show it."""
    light = bpy.data.lights.new("area", "AREA")
    light.energy, light.color, light.size = power, color(tint)[:3], size
    if height:
        light.shape, light.size_y = "RECTANGLE", height
    item = link(bpy.data.objects.new("area", light))
    item.location = location
    item.visible_camera = False
    item.visible_glossy = reflected
    return aim(item, Vector(target) - Vector(location))


def sun(direction, power, tint, angle):
    light = bpy.data.lights.new("sun", "SUN")
    light.energy, light.color, light.angle = power, color(tint)[:3], math.radians(angle)
    return aim(link(bpy.data.objects.new("sun", light)), direction)


def camera(location, target, lens=50, width=None):
    """With a width, without perspective."""
    data = bpy.data.cameras.new("camera")
    data.lens, data.clip_end = lens, 5000
    if width:
        data.type, data.ortho_scale = "ORTHO", width
    item = link(bpy.data.objects.new("camera", data))
    item.location = location
    bpy.context.scene.camera = aim(item, Vector(target) - Vector(location))
    return item


# --- Shapes -------------------------------------------------------------------------------


def mesh(vertices, faces, surface=None, smooth=False):
    data = bpy.data.meshes.new("mesh")
    data.from_pydata(vertices, [], faces)
    data.update()
    if smooth:
        data.shade_smooth()
    if surface:
        data.materials.append(surface)
    return link(bpy.data.objects.new("mesh", data))


def bevel(item, width, segments, only_sharp=None):
    modifier = item.modifiers.new("bevel", "BEVEL")
    modifier.width, modifier.segments = width, segments
    if only_sharp:
        modifier.limit_method, modifier.angle_limit = "ANGLE", math.radians(only_sharp)
    return item


def thicken(item, thickness, offset=-1):
    modifier = item.modifiers.new("thickness", "SOLIDIFY")
    modifier.thickness, modifier.offset = thickness, offset
    return item


def ball(location, radius, surface, segments=96):
    """radius: one for all, or one for each axis."""
    bpy.ops.mesh.primitive_uv_sphere_add(segments=segments, ring_count=segments // 2, radius=1, location=location)
    item = bpy.context.object
    item.scale = radius if isinstance(radius, tuple) else (radius,) * 3
    item.data.materials.append(surface)
    item.data.shade_smooth()
    return item


def boxes(limits, surface, rounded=0.0):
    """Many boxes in a single object, each as (x0, x1, y0, y1, z0, z1)."""
    vertices, faces = [], []
    sides = ((0, 3, 2, 1), (4, 5, 6, 7), (0, 1, 5, 4), (1, 2, 6, 5), (2, 3, 7, 6), (3, 0, 4, 7))
    for x0, x1, y0, y1, z0, z1 in limits:
        first = len(vertices)
        vertices += [(x, y, z) for z in (z0, z1) for x, y in ((x0, y0), (x1, y0), (x1, y1), (x0, y1))]
        faces += [tuple(first + i for i in side) for side in sides]
    item = mesh(vertices, faces, surface)
    return bevel(item, rounded, 3) if rounded else item


def prisms(pieces, surface, rounded, segments):
    """Many upright pieces in a single object, each as (outline, bottom, top, colour)."""
    vertices, faces, colors = [], [], []
    for outline, bottom, top, value in pieces:
        points = [point[:2] for point in outline]
        turn = sum(a[0] * b[1] - b[0] * a[1] for a, b in zip(points, points[1:] + points[:1]))
        if turn < 0:
            points.reverse()
        first, count = len(vertices), len(points)
        vertices += [(x, y, z) for z in (bottom, top) for x, y in points]
        faces.append(tuple(first + count + i for i in range(count)))
        for i in range(count):
            after = (i + 1) % count
            faces.append((first + i, first + after, first + count + after, first + count + i))
        colors += [value] * (count + 1)
    item = mesh(vertices, faces, surface)
    paint(item, colors)
    return bevel(item, rounded, segments, only_sharp=40)


def plate(outlines, half_depth, rounded, surface, resolution=6, rotation=(0, 0, 0)):
    """A flat drawing as a thick plate. The outlines after the first one are holes."""
    curve = bpy.data.curves.new("plate", "CURVE")
    curve.dimensions, curve.fill_mode = "2D", "BOTH"
    curve.extrude, curve.bevel_depth, curve.bevel_resolution, curve.offset = half_depth, rounded, resolution, -rounded
    for outline in outlines:
        spline = curve.splines.new("POLY")
        spline.points.add(len(outline) - 1)
        spline.use_cyclic_u = True
        for point, (x, y) in zip(spline.points, outline):
            point.co = (x, y, 0, 1)
    curve.materials.append(surface)
    item = link(bpy.data.objects.new("plate", curve))
    item.rotation_euler = rotation
    return item


def arc(x, y, radius, start, end, steps):
    angles = (math.radians(start + (end - start) * i / steps) for i in range(steps + 1))
    return [(x + radius * math.cos(a), y + radius * math.sin(a)) for a in angles]


# --- The logo -----------------------------------------------------------------------------


def logo_half(right=False):
    """Outline of half of the logo (static/logo.svg on the website): centred, 7.4 high, with y upwards."""
    points = [(25, 12)]
    for i in range(1, 13):  # Q28 12 30 14.7
        t = i / 12
        points.append(((1 - t) ** 2 * 25 + 2 * t * (1 - t) * 28 + t * t * 30, (1 - t) ** 2 * 12 + 2 * t * (1 - t) * 12 + t * t * 14.7))
    points.append((60, 55.3))
    points += arc(48, 68, 12, 0, -180, 48)
    points += arc(30, 80, 6, 0, 90, 16)
    points += arc(18, 78, 8, 90, 180, 16)
    points += arc(18, 20, 8, 180, 270, 16)
    # The arch ends in a tip as thin as paper, which a solid piece cannot have.
    shape = Polygon([((x - 48) / 10, (49 - y) / 10) for x, y in points])
    shape = shape.buffer(-0.2, quad_segs=24).buffer(0.2, quad_segs=24).simplify(0.001)
    return [(-x if right else x, y) for x, y in shape.exterior.coords[:-1]]


def logo(location, scale, dark, half=0.35):
    """The logo in its own colours, lying on XY: the left half over the right one. half is half of its thickness."""

    def surface(top, bottom, high, low):
        result = material("#ffffff", 0.28, Coat_Weight=0.5, Coat_Roughness=0.08, Emission_Strength=0.3 if dark else 0.22)
        nodes = Nodes(result)
        shade = nodes.gradient(nodes.linear(nodes.separate(nodes.coordinates())[1], high, low), [(0, top), (1, bottom)])
        nodes.set(nodes.principled, Base_Color=shade, Emission_Color=shade)
        return result

    left, right = (Polygon(logo_half(side)).simplify(0.004) for side in (False, True))
    shared = left.intersection(right)
    shared = max(getattr(shared, "geoms", [shared]), key=lambda part: part.area).simplify(0.004)
    parent = link(bpy.data.objects.new("logo", None))
    parent.location, parent.scale = location, (scale,) * 3
    for shape, look, height, depth, rounded in (
        (right, surface("#2a90e4", "#0a4fa6", 3.7, -3.7), half, half - 0.04, 0.04),
        (left, surface("#8adcff", "#1f9bea", 3.7, -3.7), 2.6 * half, half - 0.04, 0.04),
        (shared, surface("#d2f0ff", "#8fcdf6", 1.0, -1.9), 3.6 * half + 0.03, 0.012, 0.012),
    ):
        item = plate([shape.exterior.coords[:-1]], depth, rounded, look, 5)
        item.location = (0, 0, height)
        item.parent = parent


# --- Render -------------------------------------------------------------------------------


def render(path, width, height, samples, exposure=0.0, soft=False):
    """soft is the AgX curve, which holds strong lights better; without it colours stay as they are written."""
    scene = bpy.context.scene
    cycles = scene.cycles
    cycles.device, cycles.samples = "CPU", samples
    cycles.use_adaptive_sampling, cycles.adaptive_threshold = True, 0.02
    cycles.use_denoising, cycles.denoiser = True, "OPENIMAGEDENOISE"
    cycles.denoising_input_passes, cycles.denoising_prefilter = "RGB_ALBEDO_NORMAL", "ACCURATE"
    cycles.caustics_reflective, cycles.sample_clamp_indirect = False, 6
    settings = scene.render
    settings.resolution_x, settings.resolution_y, settings.resolution_percentage = width, height, 100
    settings.filepath, settings.image_settings.file_format = str(path), "PNG"
    settings.image_settings.color_depth, settings.dither_intensity = "8", 1  # without it, skies have steps
    scene.display_settings.display_device = "sRGB"
    scene.view_settings.view_transform = "AgX" if soft else "Khronos PBR Neutral"
    scene.view_settings.look = "AgX - Medium High Contrast" if soft else "None"
    scene.view_settings.exposure = exposure
    bpy.ops.render.render(write_still=True)
