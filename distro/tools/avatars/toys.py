"""What all the drawings share: materials, solid shapes, light, camera and render, on top of Blender.

The camera looks along +Y, X goes to the right and Z up. A head is a ball of about one unit at the origin."""

import math

import bpy
from mathutils import Matrix, Vector


def color(value):
    """#rrggbb in the linear values that Blender works with."""

    def linear(c):
        return c / 12.92 if c <= 0.04045 else ((c + 0.055) / 1.055) ** 2.4

    value = value.lstrip("#")
    return tuple(linear(int(value[i : i + 2], 16) / 255) for i in (0, 2, 4)) + (1.0,)


def reset():
    bpy.ops.wm.read_factory_settings(use_empty=True)
    scene = bpy.context.scene
    scene.render.engine = "CYCLES"
    scene.world = bpy.data.worlds.new("world")


# --- Materials ------------------------------------------------------------------------------


def paint(value, rough=0.42, metal=0.0, coat=0.25, soft=0.08, glow=0.0, clear=0.0):
    """Painted vinyl, like that of a toy. `soft` lets some light in; `clear` is glass."""
    key = f"{value}-{rough}-{metal}-{coat}-{soft}-{glow}-{clear}"
    if key in bpy.data.materials:
        return bpy.data.materials[key]
    material = bpy.data.materials.new(key)
    material.use_nodes = True
    node = material.node_tree.nodes["Principled BSDF"]
    values = {
        "Base Color": color(value),
        "Roughness": rough,
        "Metallic": metal,
        "Coat Weight": coat,
        "Coat Roughness": 0.15,
        "Subsurface Weight": 0 if metal or clear else soft,
        "Subsurface Radius": (0.3, 0.2, 0.15),
        "Transmission Weight": clear,
        "Emission Color": color(value),
        "Emission Strength": glow,
    }
    for name, given in values.items():
        node.inputs[name].default_value = given
    return material


# --- Shapes ---------------------------------------------------------------------------------


def finish(item, material, smooth=True):
    if isinstance(material, str):
        material = paint(material)
    item.data.materials.clear()
    item.data.materials.append(material)
    if smooth:
        for face in item.data.polygons:
            face.use_smooth = True
    return item


def ball(material, at=(0, 0, 0), size=1.0, turn=(0, 0, 0)):
    """An ellipsoid: `size` is its radius, or one for each axis. `turn`, in degrees."""
    size = (size,) * 3 if isinstance(size, (int, float)) else size
    bpy.ops.mesh.primitive_uv_sphere_add(segments=96, ring_count=48, location=at, rotation=[math.radians(a) for a in turn])
    item = bpy.context.object
    item.scale = size
    return finish(item, material)


def cone(material, at, low, high, height, turn=(0, 0, 0), flat=1.0, round_=0.08):
    """A cone or a cylinder with rounded edges, standing on Z."""
    bpy.ops.mesh.primitive_cone_add(vertices=96, radius1=low, radius2=high, depth=height, location=at, rotation=[math.radians(a) for a in turn])
    item = bpy.context.object
    item.scale = (1, flat, 1)
    if round_:
        edge = item.modifiers.new("edge", "BEVEL")
        edge.width, edge.segments, edge.limit_method = round_, 8, "ANGLE"
    finish(item, material)
    smooth = item.modifiers.new("normals", "WEIGHTED_NORMAL")
    smooth.keep_sharp = False
    return item


def box(material, at, size, turn=(0, 0, 0), round_=0.1):
    """`size` is the whole width, depth and height."""
    bpy.ops.mesh.primitive_cube_add(size=1, location=at, rotation=[math.radians(a) for a in turn])
    item = bpy.context.object
    item.scale = size
    bpy.ops.object.transform_apply(location=False, rotation=False, scale=True)
    edge = item.modifiers.new("edge", "BEVEL")
    edge.width, edge.segments = round_, 10
    finish(item, material)
    item.modifiers.new("normals", "WEIGHTED_NORMAL")
    return item


def ring(material, at, radius, thick, turn=(90, 0, 0), size=(1, 1, 1)):
    bpy.ops.mesh.primitive_torus_add(
        major_segments=96, minor_segments=32, major_radius=radius, minor_radius=thick, location=at, rotation=[math.radians(a) for a in turn]
    )
    item = bpy.context.object
    item.scale = size
    return finish(item, material)


def tube(material, points, thick, tip=1.0):
    """A rounded line through some points. `tip` is how thick it ends, compared with where it starts."""
    curve = bpy.data.curves.new("tube", "CURVE")
    curve.dimensions, curve.bevel_depth, curve.bevel_resolution, curve.use_fill_caps = "3D", thick, 12, True
    line = curve.splines.new("NURBS")
    line.points.add(len(points) - 1)
    for i, (point, place) in enumerate(zip(line.points, points)):
        point.co = (*place, 1)
        point.radius = 1 + (tip - 1) * i / (len(points) - 1)
    line.use_endpoint_u, line.order_u, line.resolution_u = True, 3, 24
    item = bpy.data.objects.new("tube", curve)
    bpy.context.scene.collection.objects.link(item)
    curve.materials.append(paint(material) if isinstance(material, str) else material)
    for end, scale in ((points[0], 1.0), (points[-1], tip)):
        ball(material, end, thick * scale)
    return item


def melt(material, parts, detail=0.03, soft=12):
    """Joins some shapes into a single one, without seams, as if they were made of clay."""
    bpy.ops.object.select_all(action="DESELECT")
    for part in parts:
        part.select_set(True)
    bpy.context.view_layer.objects.active = parts[0]
    bpy.ops.object.convert(target="MESH")
    bpy.ops.object.join()
    item = bpy.context.object
    bpy.ops.object.transform_apply(location=True, rotation=True, scale=True)
    remesh = item.modifiers.new("melt", "REMESH")
    remesh.mode, remesh.voxel_size, remesh.use_smooth_shade = "VOXEL", detail, True
    relax = item.modifiers.new("soft", "SMOOTH")
    relax.factor, relax.iterations = 0.5, soft
    return finish(item, material)


def half(item, normal, at=(0, 0, 0)):
    """Keeps only the side that `normal` does not point to, and closes the cut."""
    bpy.ops.object.select_all(action="DESELECT")
    item.select_set(True)
    bpy.context.view_layer.objects.active = item
    bpy.ops.object.convert(target="MESH")
    bpy.ops.object.mode_set(mode="EDIT")
    bpy.ops.mesh.select_all(action="SELECT")
    bpy.ops.mesh.bisect(plane_co=at, plane_no=normal, clear_outer=True, use_fill=True)
    bpy.ops.object.mode_set(mode="OBJECT")
    return item


def both(make, *args, **options):
    """Does something at the left and at the right: `make` gets -1 and 1."""
    return [make(side, *args, **options) for side in (-1, 1)]


# --- Light, camera and render ---------------------------------------------------------------


def light(at, power, size, tint="#ffffff", target=(0, 0, 0)):
    data = bpy.data.lights.new("light", "AREA")
    data.energy, data.size, data.color = power, size, color(tint)[:3]
    item = bpy.data.objects.new("light", data)
    item.location = at
    item.rotation_euler = (Vector(target) - Vector(at)).to_track_quat("-Z", "Y").to_euler()
    bpy.context.scene.collection.objects.link(item)


def studio(rim="#ffffff", fill="#dfe8ff", sky=0.45):
    """A big soft light in front, and one behind that draws the outline."""
    world = bpy.context.scene.world
    world.use_nodes = True
    world.node_tree.nodes["Background"].inputs[0].default_value = color(fill)
    world.node_tree.nodes["Background"].inputs[1].default_value = sky
    light((-3.5, -5, 5), 520, 4)
    light((5, -4, 1), 130, 5, fill)
    light((3.2, 4, 3.5), 620, 2.5, rim)
    light((-4, 3.5, 1.5), 330, 2.5, rim)


def shoot(path, pixels, at=(0, -9, 0.4), target=(0, 0, 0), view=3.3, samples=96, threads=0):
    """`view` is how many units fit across the picture. The background is left transparent."""
    scene = bpy.context.scene
    data = bpy.data.cameras.new("camera")
    camera = bpy.data.objects.new("camera", data)
    camera.location = at
    direction = Vector(target) - Vector(at)
    camera.rotation_euler = direction.to_track_quat("-Z", "Y").to_euler()
    data.lens_unit = "FOV"
    data.angle = 2 * math.atan(view / 2 / direction.length)
    scene.collection.objects.link(camera)
    scene.camera = camera
    render = scene.render
    render.resolution_x, render.resolution_y = pixels if isinstance(pixels, tuple) else (pixels, pixels)
    render.film_transparent = True
    render.image_settings.file_format, render.image_settings.color_mode = "PNG", "RGBA"
    render.filepath = path
    if threads:
        render.threads_mode, render.threads = "FIXED", threads
    scene.cycles.samples, scene.cycles.use_denoising = samples, True
    scene.cycles.max_bounces = 8
    # The one that keeps the colours as they were chosen: with AgX, white comes out grey.
    scene.view_settings.view_transform = "Khronos PBR Neutral"
    bpy.ops.render.render(write_still=True)


__all__ = [name for name in dir() if not name.startswith("_")] + ["Matrix"]
