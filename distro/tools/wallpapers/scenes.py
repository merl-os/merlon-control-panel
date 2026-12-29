"""The scenes. Each function builds one, by day or by night, and returns how to develop the picture.

Those with more pieces are in collage.py, and those in LOGO also have a version with the logo.
"""

import math
import random
import tempfile
from pathlib import Path

import bpy
from mathutils import Vector, noise
from PIL import Image, ImageDraw, ImageFilter
from shapely import affinity
from shapely.geometry import Polygon
from shapely.ops import unary_union

from blender import (
    XZ, Nodes, arc, area, ball, bevel, blend, boxes, camera, color, emissive, link, logo_half, logo_parts, material, mesh, paint, painted, plate,
    prisms, ramp, reset, sun, thicken, world,
)  # fmt: skip


def triangles(side, columns, rows):
    """The triangles of a grid, as (outline, x, y of its middle)."""
    height = side * 3**0.5 / 2
    for j in range(*rows):
        for i in range(-columns, columns + 1):
            x, y = i * side / 2, j * height
            if (i + j) % 2 == 0:
                outline = [(x - side / 2, y), (x + side / 2, y), (x, y + height)]
            else:
                outline = [(x - side / 2, y + height), (x, y), (x + side / 2, y + height)]
            yield outline, x, y + height / 2


# --- Geometry, between Plasma and Windows 11 ----------------------------------------------


def ribbon(path, width, bottom, step, colors, surface):
    """A strip of paper folded over itself at each corner of its path; it rises by step in each stretch."""
    points = [Vector(point) for point in path]
    ways = [(b - a).normalized() for a, b in zip(points, points[1:])]

    def side(i, sign):
        """Where one of the sides of a stretch starts and ends: at the line of the fold."""
        way = ways[i]
        across = Vector((-way.y, way.x)) * sign * width / 2
        for corner, other in ((points[i], i - 1), (points[i + 1], i + 1)):
            if 0 <= other < len(ways):
                fold = (way + ways[other]).normalized()
                along = -(across.x * fold.y - across.y * fold.x) / (way.x * fold.y - way.y * fold.x)
                yield corner + across + way * along
            else:
                yield corner + across

    steps = 24
    for i in range(len(ways)):
        left, right = list(side(i, 1)), list(side(i, -1))
        vertices, faces, shades = [], [], []
        for n in range(steps + 1):
            t = n / steps
            height = bottom + step * (i + t * t * (3 - 2 * t))
            vertices += [(*start.lerp(end, t), height) for start, end in (left, right)]
            shades += [blend(color(colors[i][0]), color(colors[i][1]), t)] * 2
            if n:
                k = 2 * n
                faces.append((k - 2, k, k + 1, k - 1))
        item = mesh(vertices, faces, surface, smooth=True)
        layer = item.data.color_attributes.new("color", "FLOAT_COLOR", "CORNER")
        for corner in item.data.loops:
            layer.data[corner.index].color = shades[corner.vertex_index]
        bevel(thicken(item, 0.05, 0), 0.02, 2, only_sharp=30)


def shaded_paper(high, low, top, bottom):
    result = material("#ffffff", 0.38, Sheen_Weight=0.15, Coat_Weight=0.2, Coat_Roughness=0.2)
    nodes = Nodes(result)
    height = nodes.linear(nodes.separate(nodes.coordinates())[1], top, bottom)
    nodes.set(nodes.principled, Base_Color=nodes.gradient(height, [(0, high), (1, low)]))
    return result


def ribbons(dark, with_logo):
    """A folded ribbon that draws an M, over a floor of triangles."""
    reset()
    random.seed(2)
    tones = [(0, "#071a48"), (0.5, "#101f5c"), (1, "#251a55")] if dark else [(0, "#8cc4fb"), (0.45, "#cfe4fd"), (1, "#d9d0fb")]
    floor = []
    for outline, x, middle in triangles(1.5, 24, (-10, 13)):
        y = middle - 1.5 * 3**0.5 / 4
        tile = Polygon(outline).buffer(-0.010 if dark else -0.018, join_style=2).exterior.coords[:-1]
        height = random.uniform(-0.012, 0.012)
        floor.append((tile, -1, height, ramp(tones, 0.5 + x * 0.045 - y * 0.04 + random.uniform(-0.05, 0.05))))
    prisms(floor, painted(0.3, Coat_Weight=0.4, Coat_Roughness=0.12), 0.005 if dark else 0.02, 2)
    if dark:
        # Without something under the joints, that shines as the tiles do, they are black lines.
        joints = material("#2a4590", 0.3, Coat_Weight=0.4, Coat_Roughness=0.12)
        mesh([(-20, -12, -0.018), (20, -12, -0.018), (20, 14, -0.018), (-20, 14, -0.018)], [(0, 1, 2, 3)], joints)

    paper = painted(0.38, Sheen_Weight=0.15, Coat_Weight=0.2, Coat_Roughness=0.2)

    def zigzag(x, y, count, length):
        path = [(x, y)]
        for i in range(count):
            angle = math.radians(60 if i % 2 else -60)
            path.append((path[-1][0] + math.cos(angle) * length, path[-1][1] + math.sin(angle) * length))
        return path

    if dark:
        front = [
            ("#062a80", "#1a74e0"), ("#3c98f0", "#1450b8"), ("#2c49c4", "#6b46c4"),
            ("#8d52c8", "#d0587c"), ("#e8693f", "#f5a06c"), ("#f2895c", "#c8452c"),
        ]  # fmt: skip
        back = [("#1a3c8c", "#0d2158"), ("#122a6a", "#24509f")] * 4
    else:
        front = [
            ("#0b55cc", "#3aa4f6"), ("#8fd2ff", "#3f9af4"), ("#5f86f2", "#b09af6"),
            ("#dcb2f4", "#ff9f8a"), ("#ff8f6e", "#ffc79a"), ("#ffb48c", "#ff7d5c"),
        ]  # fmt: skip
        back = [("#ffffff", "#c6e2ff"), ("#a9d4ff", "#f2f8ff")] * 4
    ribbon(zigzag(-14, 3.0, 8, 7.0), 0.8, 0.7, 0.12, back, paper)
    if with_logo:
        # The ribbon comes from both sides, folds, and goes on as the logo: the same paper, at the same height.
        for side, colors in ((-1, front[:2]), (1, [front[4][::-1], front[3][::-1]])):
            foot = Vector((side * 2.2, -2.2))
            top = foot + Vector((side * 0.5, 3**0.5 / 2)) * 6.9
            ribbon([top + Vector((side * 0.5, -(3**0.5) / 2)) * 9, top, foot], 2.5, 1.7, 0.27, colors, paper)
        for (shape, high, low), height in zip(logo_parts(0.92, 0, 0.1, whole=True), (2.45, 2.31, 2.47)):
            item = plate([shape.exterior.coords[:-1]], 0.04, 0.02, shaded_paper(high, low, 3.5, -3.3), 3)
            item.location = (0, 0, height)
    else:
        ribbon(zigzag(-12, 3.35, 6, 8.0), 2.7, 1.7, 0.5, front, paper)

    if dark:
        world("#1a3f8a", "#050a1c", 0.35)
        area((-9, 9, 13), (0, 0, 0), 5, 2300, "#8dbcff")
        area((12, -4, 8), (2, 0, 0), 4, 600, "#ff9a70")
    else:
        world("#ffffff", "#cfe2fa", 0.75)
        sun((0.5, -0.55, -0.62), 2.5, "#fff0de", 5)
    camera((0, -5.5, 26), (0, -0.1, 1.5), 50)
    return dict(exposure=0.15 if dark else -0.05)


def layers(dark, with_logo):
    """Sheets with a hexagon cut out, each one turned a little, that go down to a warm light."""
    reset()
    if dark:
        tones = [(0, "#ffb48a"), (0.10, "#f07a4e"), (0.28, "#8a45bc"), (0.48, "#3a44c0"), (0.7, "#0f3f9c"), (1, "#050f30")]
    else:
        tones = [(0, "#ffd9c2"), (0.12, "#ffb596"), (0.3, "#c3adfa"), (0.5, "#8cc6ff"), (0.72, "#3d9cf5"), (1, "#1566da")]
    sheet = [(-25.2, -18), (25.2, -18), (25.2, 18), (-25.2, 18)]
    count = 11
    # With the logo, the smallest ones take its outline little by little.
    for k in range(0 if with_logo else -4, count):
        hole = Polygon(arc(0, 0, 4.6 + k * 1.02 + 0.035 * k * abs(k), 0, 300, 5))
        hole = affinity.translate(affinity.rotate(hole, 3 + k * 5.2, origin=(0, 0)), 0.10 * k, -0.04 * k)
        hole = hole.buffer(-0.5, quad_segs=12).buffer(0.5, quad_segs=12).simplify(0.002)
        if k >= 0:
            tone = ramp(tones, 0.10 + 0.9 * k / (count - 1))
            light = max(0, 0.34 - 0.07 * k)
        else:
            tone = blend(ramp(tones, 0.10), color("#ffc08a" if dark else "#fff1e4"), -k / 5)
            light = 0.34 - 0.10 * k
        surface = material("#ffffff", 0.45, Coat_Weight=0.2, Coat_Roughness=0.2, Emission_Strength=light * (0.6 if dark else 0.25))
        nodes = Nodes(surface)
        nodes.set(nodes.principled, Base_Color=tone, Emission_Color=tone)
        plate([sheet, hole.exterior.coords[:-1]], 0.05, 0.03, surface, 3).location = (0, 0, k * 0.48)

    if with_logo:
        whole = unary_union([shape for shape, _, _ in logo_parts(0.74, 0.02, 0.05)])
        for k, wider in ((-1, 0.62), (-2, 0.31), (-3, 0)):
            hole = whole.buffer(wider, quad_segs=32).buffer(0.12, quad_segs=16).buffer(-0.12, quad_segs=16).simplify(0.0005)
            tone = blend(ramp(tones, 0.10), color("#ffc08a" if dark else "#fff1e4"), -k / 4)
            surface = material("#ffffff", 0.45, Coat_Weight=0.2, Coat_Roughness=0.2, Emission_Strength=(0.34 - 0.06 * k) * (0.6 if dark else 0.25))
            nodes = Nodes(surface)
            nodes.set(nodes.principled, Base_Color=tone, Emission_Color=tone)
            plate([sheet, hole.exterior.coords[:-1]], 0.05, 0.03, surface, 3).location = (0, 0, k * 0.42)
        # At the bottom, its colours: each part is one more sheet.
        for (shape, high, low), height in zip(logo_parts(0.80, 0.02, 0.05, whole=True), (-1.62, -1.86, -1.60)):
            item = shaded_paper(high, low, 3.0, -2.9)
            nodes = Nodes(item)
            shade = nodes.principled.inputs["Base Color"].links[0].from_socket
            nodes.set(nodes.principled, Emission_Color=shade, Emission_Strength=0.35 if dark else 0.15)
            plate([shape.exterior.coords[:-1]], 0.04, 0.02, item, 3).location = (0, 0, height)

    bottom = material("#ffffff", 0.6, Emission_Strength=0.75 if dark else 0.45)
    nodes = Nodes(bottom)
    distance = nodes.add("VectorMath", {"operation": "LENGTH"}, _0=nodes.coordinates()).outputs["Value"]
    glow = [(0, "#ffc79c"), (1, "#b8482f")] if dark else [(0, "#fff6ec"), (1, "#ffcdb2")]
    shade = nodes.gradient(nodes.linear(distance, 0, 5.2), glow, "EASE")
    nodes.set(nodes.principled, Base_Color=shade, Emission_Color=shade)
    z = -2.5
    mesh([(-20, -20, z), (20, -20, z), (20, 20, z), (-20, 20, z)], [(0, 1, 2, 3)], bottom)

    if dark:
        world("#1a3f8a", "#050a1c", 0.35)
        sun((0.5, -0.55, -0.6), 1.7, "#a9c8ff", 3)
    else:
        world("#ffffff", "#cfe2fa", 0.75)
        sun((0.5, -0.55, -0.62), 2.4, "#fff0de", 4)
    camera((0, -3.5, 27), (0, 0, 1.2), 50)
    return dict(exposure=0.15 if dark else -0.05)


def mosaic(dark, with_logo):
    """A relief of triangles. The logo is only hinted at: the ones that fall in it are a little higher and take some of its colour."""
    reset()
    random.seed(21)
    if dark:
        tones = [(0, "#061a4a"), (0.3, "#0f4fb4"), (0.52, "#3a3fb8"), (0.76, "#7a3fb0"), (1, "#f07a4a")]
    else:
        tones = [(0, "#1d6fe0"), (0.28, "#5db4f7"), (0.5, "#d5ecff"), (0.72, "#c3b4f8"), (1, "#ff9f7a")]
    pieces = []
    parts = logo_parts(0.88, 0, 0.4) if with_logo else []
    outline = unary_union([shape for shape, _, _ in parts])
    if with_logo and not dark:
        shades = ("#7fdcff", "#2fa8f0"), ("#3f92ea", "#2a62c8"), ("#f4fbff", "#e4f4ff")
        parts = [(part[0], *pair) for part, pair in zip(parts, shades)]
    chance = random.Random(4)
    for corners, x, y in triangles(0.92, 30, (-12, 17)):
        tone = 0.5 + 0.040 * x - 0.055 * y + 0.16 * math.sin(x * 0.33 + y * 0.21 + 0.7) + random.uniform(-0.07, 0.07)
        height = 0.9 * math.sin(x * 0.30 + 0.5) * math.cos(y * 0.38 - 0.4) + 0.35 * math.sin(x * 0.55 - y * 0.5)
        height += random.uniform(-0.11, 0.11)
        whole = Polygon(corners)
        tiles = [whole]
        if parts and (0.06 < whole.intersection(outline).area / whole.area < 0.94 or chance.random() < 0.07):
            # Smaller ones follow the outline better. There are some in other places too, so that they do not give it away.
            a, b, c = (Vector(corner) for corner in corners)
            ab, bc, ca = (a + b) / 2, (b + c) / 2, (c + a) / 2
            tiles = [Polygon(small) for small in ((a, ab, ca), (ab, b, bc), (ca, bc, c), (ab, bc, ca))]
        for tile in tiles:
            shade, top = ramp(tones, tone), height + (chance.uniform(-0.05, 0.05) if len(tiles) > 1 else 0)
            for shape, above, below in parts:
                low, high = shape.bounds[1], shape.bounds[3]
                if tile.intersection(shape).area / tile.area > 0.5:
                    t = min(1, max(0, (high - y) / (high - low)))
                    shade = blend(shade, blend(color(above), color(below), t), 0.48 if dark else 0.62)
                    top += 0.12
            pieces.append((tile.buffer(-0.012, join_style=2).exterior.coords[:-1], -3, top, shade))
    prisms(pieces, painted(0.36, Coat_Weight=0.3, Coat_Roughness=0.15), 0.028, 3)

    if dark:
        world("#1a3f8a", "#050a1c", 0.35)
        sun((0.62, -0.45, -0.5), 2.3, "#a9c8ff", 3)
        area((-9, 8, 7), (0, 0, 0), 5, 650, "#6aa8ff")
        area((11, -6, 5), (2, 0, 0), 4, 520, "#ff8a5c")
    else:
        world("#ffffff", "#bcd6f6", 0.75)
        sun((0.6, -0.5, -0.55), 2.7, "#fff1e0", 4)
    camera((0, -7.5, 21), (0, 0.05, 0), 46)
    return dict(exposure=0.15 if dark else -0.05)


def pressed_on(surface, eye, parts, reach=4):
    """Presses the logo on a material made with painted(), as on paper: it is the edges that show it, and a little more light.

    parts are (shape, height, colour, how much of it). It falls where it is seen from eye on the plane z = 0: that way it goes
    whole from one sheet to another, with the folds and the shadows of each.
    """
    size = 4096
    height, tints = Image.new("L", (size, size)), []
    for shape, level, _, _ in parts:
        outline = [((x / reach + 1) * size / 2, (1 - y / reach) * size / 2) for x, y in shape.buffer(0.002).exterior.coords]
        ImageDraw.Draw(height).polygon(outline, fill=round(level * 255))
        tints.append(Image.new("L", (size, size)))
        for tint in tints:
            ImageDraw.Draw(tint).polygon(outline, fill=255 if tint is tints[-1] else 0)
    nodes = Nodes(surface)
    x, y, z = nodes.separate(nodes.add("NewGeometry").outputs["Position"])
    away = nodes.math("DIVIDE", eye.z, nodes.math("SUBTRACT", eye.z, z))
    x, y = (nodes.math("ADD", start, nodes.math("MULTIPLY", nodes.math("SUBTRACT", value, start), away)) for value, start in ((x, eye.x), (y, eye.y)))
    place = nodes.add("CombineXYZ", _0=nodes.linear(x, -reach, reach), _1=nodes.linear(y, -reach, reach)).outputs[0]

    def drawn(picture):
        with tempfile.TemporaryDirectory() as folder:
            path = Path(folder, "logo.png")
            picture.save(path)
            image = bpy.data.images.load(str(path))
            image.colorspace_settings.name = "Non-Color"
            image.pack()
        return nodes.add("TexImage", {"image": image, "extension": "CLIP"}, Vector=place).outputs[0]

    result = nodes.add("VertexColor", {"layer_name": "color"}).outputs[0]
    soft = [tint.filter(ImageFilter.GaussianBlur(2)) for tint in tints]
    for mask, (_, _, tone, amount) in zip(nodes.add("SeparateColor", _0=drawn(Image.merge("RGB", soft))).outputs, parts):
        result = nodes.mix(nodes.math("MULTIPLY", mask, amount), result, tone)
    nodes.set(nodes.principled, Base_Color=result)
    nodes.bump(drawn(height.filter(ImageFilter.GaussianBlur(30))), 1.0, 0.08)


def facets(dark, with_logo):
    """Sheets of cut faces that open like a fan from below the screen."""
    reset()
    if dark:
        tones = [(0, "#04143c"), (0.32, "#0c48a8"), (0.55, "#2f6fe0"), (0.78, "#6a3fb4"), (1, "#ef7446")]
    else:
        tones = [(0, "#0b56c8"), (0.3, "#2f97f0"), (0.55, "#9fd4ff"), (0.78, "#b9a5f6"), (1, "#ffa888")]
    surface = painted(0.42, Coat_Weight=0.25, Coat_Roughness=0.2)
    sheets, long, wide = 8, 26, 9
    eye = Vector((0, -4, 34))
    if with_logo:
        parts = logo_parts(0.92, 0, 0.1, whole=True)
        left, right, shared = ("#7fb8ff", "#3f8cff", "#cfe2ff") if dark else ("#7fdcff", "#3f86e6", "#ffffff")
        looks = (0.7, left, 0.33), (0.4, right, 0.33), (1, shared, 0.22)
        pressed_on(surface, eye, [(part[0], *look) for part, look in zip(parts, looks)])
    for k in range(sheets):
        chance = random.Random(k)
        vertices, faces = [], []
        for u in range(long + 1):
            for v in range(wide + 1):
                radius = 1.5 + 36 * u / long + (chance.uniform(-0.5, 0.5) if 0 < v < wide else 0)
                t = v / wide + (chance.uniform(-0.045, 0.045) if 0 < v < wide and 0 < u < long else 0)
                angle = math.radians(2 + k * 12.5 + 24 * t) + 0.020 * (radius - 12) - 0.0009 * (radius - 12) ** 2
                height = (sheets - k) * 0.85 + 1.215 * (1 - t) ** 2.2 - 1.1 * t + 0.35 * math.sin(radius * 0.28 + k)
                vertices.append((-9.5 + radius * math.cos(angle), -11.5 + radius * math.sin(angle), height))
        for u in range(long):
            for v in range(wide):
                a = u * (wide + 1) + v
                b = a + wide + 1
                faces += [(a, b, b + 1), (a, b + 1, a + 1)] if (u + v) % 2 else [(a, b, a + 1), (b, b + 1, a + 1)]
        shades = []
        for index, face in enumerate(faces):
            x, y = (sum(vertices[corner][axis] for corner in face) / 3 for axis in (0, 1))
            across = (index // 2 % wide) / wide
            t = -0.02 + 1.02 * k / (sheets - 1) + 0.18 * across - 0.006 * (x + y)
            tone = ramp(tones, t + chance.uniform(-0.045, 0.045))
            shades.append((tone, chance.uniform(0.9, 1.1)))
        item = mesh(vertices, faces, surface)
        paint(item, [(*(c * shine for c in tone[:3]), 1) for tone, shine in shades])
        thicken(item, 0.07)

    if dark:
        world("#1a3f8a", "#050a1c", 0.3)
        sun((0.35, -0.75, -0.5), 1.5, "#b4ceff", 5)
        area((-10, 9, 16), (0, 0, 3), 5, 900, "#5aa2ff")
        area((-15, -2, 13), (-8, 0, 4), 4, 900, "#ffb08c")
    else:
        world("#ffffff", "#cfe2fa", 0.7)
        sun((0.35, -0.7, -0.55), 2.8, "#fff0de", 5)
    camera(eye, (0, 0, 2), 58)
    return dict(exposure=0.15 if dark else -0.05)


# --- What the name says: a merlon is the solid part between two gaps of a battlement ------


def haze(base, low, high, amount, bottom, top):
    """Something seen through air, that is thicker at the bottom."""
    result = material(base, 0.9)
    nodes = Nodes(result)
    height = nodes.separate(nodes.add("NewGeometry").outputs["Position"])[2]
    air = nodes.add("Emission", _0=nodes.mix(nodes.linear(height, bottom, top), low, high))
    nodes.cover(nodes.smooth(height, bottom, top, min(1, amount + 0.45), amount), air)
    return result


def blackbird(location, scale, turn):
    """Merle, in French."""
    plumage = material("#0e1118", 0.62, Sheen_Weight=0.35, Sheen_Roughness=0.4, Specular_IOR_Level=0.35)
    nodes = Nodes(plumage)
    lean = (0, math.radians(-32), 0)
    feathers = nodes.add("TexVoronoi", {"feature": "SMOOTH_F1"}, Vector=nodes.stretched((5.5, 13, 13), lean), Smoothness=0.25)
    barbs = nodes.noise(3, 6, nodes.stretched((3, 26, 26), lean))
    nodes.bump(nodes.math("MULTIPLY_ADD", barbs, 0.5, feathers.outputs["Distance"]), 0.55, 0.05, invert=True)
    orange = material("#ff8a12", 0.4)
    black = material("#050505", 0.05)

    parts = []
    for position, size, tilt in (
        ((0, 0, 0), (1.0, 0.62, 0.66), -28),
        ((0.45, 0, 0.36), (0.62, 0.52, 0.56), -35),
        ((0.80, 0, 0.86), (0.42, 0.38, 0.39), 0),
        ((-0.75, 0, -0.38), (0.7, 0.36, 0.32), -32),
        ((-1.65, 0, -0.85), (0.95, 0.20, 0.10), -28),
        ((-0.35, 0.42, -0.02), (0.95, 0.16, 0.38), -30),
        ((-0.35, -0.42, -0.02), (0.95, 0.16, 0.38), -30),
    ):
        part = ball(position, size, plumage, 48)
        part.rotation_euler = (0, math.radians(tilt), 0)
        parts.append(part)
    bpy.ops.object.select_all(action="DESELECT")
    for part in parts:
        part.select_set(True)
    bpy.context.view_layer.objects.active = parts[0]
    bpy.ops.object.join()
    body = bpy.context.object
    skin = body.modifiers.new("skin", "REMESH")
    skin.mode, skin.voxel_size, skin.use_smooth_shade = "VOXEL", 0.035, True
    relax = body.modifiers.new("relax", "SMOOTH")
    relax.iterations, relax.factor = 10, 0.6

    bpy.ops.mesh.primitive_cone_add(vertices=32, radius1=0.12, radius2=0.012, depth=0.52, location=(1.38, 0, 0.86))
    beak = bpy.context.object
    beak.rotation_euler, beak.scale = (0, math.radians(94), 0), (1.15, 0.8, 1)
    beak.data.shade_smooth()
    rest = [beak]
    for side in (-1, 1):
        rest.append(ball((0.95, side * 0.33, 0.93), (0.085, 0.05, 0.085), orange, 48))
        rest.append(ball((0.96, side * 0.35, 0.93), (0.06, 0.05, 0.06), black, 48))
        for length, x, z, lying in ((0.75, 0.05, -0.95, False), (0.5, 0.18, -1.31, True)):
            bpy.ops.mesh.primitive_cylinder_add(radius=0.035, depth=length, location=(x, side * 0.2, z))
            rest.append(bpy.context.object)
            rest[-1].rotation_euler = (0, math.pi / 2 if lying else 0, 0)
    for part in rest:
        if not part.data.materials:
            part.data.materials.append(orange)

    parent = link(bpy.data.objects.new("bird", None))
    for part in [body, *rest]:
        part.parent = parent
    parent.location = (location[0], location[1], location[2] + 1.33 * scale)
    parent.scale, parent.rotation_euler = (scale,) * 3, (0, 0, math.radians(turn))


def battlements(dark):
    """Walls over the hills, in the mist, and a blackbird on the nearest merlon."""
    reset()
    random.seed(5)
    if dark:
        world("#13275a", "#3b5c9c", 0.45, [(0, "#3b5c9c"), (0.2, "#1f3a75"), (0.55, "#0c1b42"), (1, "#050b20")], 0.6)
        low, high, stone, grass, near = "#33528f", "#17305f", "#1c3363", "#0d1e44", "#0a1530"
    else:
        world("#8fc0f2", "#ffe9d2", 0.8, [(0, "#fff0dc"), (0.18, "#f3e6e0"), (0.45, "#bcd9f4"), (1, "#5fa6e8")], 0.6)
        low, high, stone, grass, near = "#fbeee2", "#b9d6f2", "#5c86b8", "#33689f", "#274c7a"

    hills = [(34, 3.0, 0.2, -4.4, 0.06), (62, 5.6, 1.9, -3.6, 0.30), (110, 10, 4.0, -1.0, 0.50), (190, 19, 0.7, 5, 0.66), (330, 34, 2.6, 20, 0.80)]
    for index, (y, amplitude, phase, base, air) in enumerate(hills):
        far = y / 34  # everything grows with the distance, to look the same size

        def ridge(x):
            return base + amplitude * (0.75 * math.sin(x / far * 0.085 + phase) + 0.35 * math.sin(x / far * 0.21 + phase * 2.3))

        width = int(44 * far * 1.05)
        bottom, top = base - amplitude - 3 * far, base + amplitude + 3 * far
        vertices, faces, steps = [], [], 260
        for n in range(steps + 1):
            x = -width + 2 * width * n / steps
            for q, (dy, dz) in enumerate(((-9, -9), (-4, -3.2), (-1.5, -0.7), (0, 0), (3, -3))):
                bump = 0.5 * far * noise.noise(Vector((x / far * 0.25, q * 1.7, index))) if q != 3 else 0
                vertices.append((x, y + dy * far, ridge(x) + dz * far + bump))
            if n:
                faces += [(5 * n + q - 5, 5 * n + q, 5 * n + q + 1, 5 * n + q - 4) for q in range(4)]
        mesh(vertices, faces, haze(grass, low, high, air, bottom, top), smooth=True)

        # The wall goes up and down in steps, with a tower now and then.
        size = 0.5 * far * (1 if index < 2 else 1.15)
        merlon = 0.62 * size
        walls, windows = [], []
        x, count, level, tower = -width, 0, None, random.randint(8, 20)
        while x < width:
            ground = ridge(x)
            if count % 6 == 0 or level is None:
                level = round(max(ground, ridge(x + 6 * merlon)) / (0.5 * size)) * 0.5 * size
            crown = level + 1.25 * size + (0.62 * size if count % 2 == 0 else 0)
            walls.append((x, x + merlon * 1.001, y - 0.45 * size, y + 0.45 * size, ground - 4 * size, crown))
            x += merlon
            count += 1
            if count < tower:
                continue
            wide, roof, eave = 2.5 * size, level + (3.1 + random.random() * 1.6) * size, 0.18 * size
            walls.append((x, x + wide, y - 1.25 * size, y + 1.25 * size, ground - 5 * size, roof))
            walls.append((x - eave, x + wide + eave, y - 1.43 * size, y + 1.43 * size, roof - 0.25 * size, roof + 0.2 * size))
            part, deep = (wide + 2 * eave) / 5, 2.86 * size / 5
            for a in (0, 2, 4):
                for b in (0, 2, 4):
                    if (a, b) != (2, 2):
                        left, front = x - eave + a * part, y - 1.43 * size + b * deep
                        walls.append((left, left + part, front, front + deep, roof + 0.15 * size, roof + 0.85 * size))
            windows.append((x + wide * 0.42, x + wide * 0.58, y - 1.27 * size, y - 1.2 * size, roof - 1.35 * size, roof - 0.75 * size))
            x += wide
            count, level, tower = 0, None, random.randint(34, 64)
        boxes(walls, haze(stone, low, high, air * 0.92, bottom, top), 0.02 * far)
        if dark:
            boxes(windows, emissive("#ff9d3c", 1.6))
        elif index < 3:
            boxes(windows, haze("#1c3a63", low, high, air * 0.9, bottom, top))

    wall = material(near, 0.85)
    nodes = Nodes(wall)
    nodes.bump(nodes.noise(3, 9), 0.25, 0.05)
    merlons = [(i * 3.3 - 1.30, i * 3.3 + 0.60, 11.4, 12.6, -3.2, -1.75) for i in range(-6, 7)]
    boxes([(-30, 30, 11.4, 12.6, -14, -3.0), *merlons], wall, 0.07)
    blackbird((-3.7, 12, -1.75), 0.5, -14)

    if dark:
        sun((0.55, 0.5, -0.6), 1.5, "#a9c4ff", 1.5)
        area((-9, 5, 3), (-3.7, 12, -1), 3, 170, "#ffb673")
        moon = emissive("#ffffff", 1.5)
        nodes = Nodes(moon)
        spots = nodes.gradient(nodes.noise(2.2, 5, nodes.coordinates("Generated")), [(0.38, "#b9c8ea"), (0.62, "#f6f9ff")])
        nodes.set(nodes.principled, Emission_Color=spots)
        ball((400, 1500, 375), 62, moon)
        bpy.ops.mesh.primitive_ico_sphere_add(radius=1)
        star = bpy.context.object.data
        bpy.data.objects.remove(bpy.context.object)
        star.materials.append(emissive("#dfe9ff", 2.2))
        for _ in range(420):
            item = link(bpy.data.objects.new("star", star))
            item.location = (random.uniform(-1500, 1500), 1900, random.uniform(150, 1150))
            item.scale = (random.choice((0.6, 0.7, 0.8, 1, 1.5)),) * 3
    else:
        sun((0.75, 0.25, -0.38), 4.2, "#ffe2bd", 2)
    camera((0, 0, 0), (0, 100, 6), 38)
    return dict(exposure=0.5, soft=True) if dark else dict(exposure=0)


def arches(dark):
    """An arcade with battlements over the water, at dusk and at night."""
    reset()
    if dark:
        world("#1a3a78", "#3a2f7a", 0.35, [(0, "#4a4590"), (0.3, "#232f6b"), (1, "#060b1e")], 0.45, in_reflections=True)
    else:
        sky = [(0, "#ffc99a"), (0.2, "#ffdcc0"), (0.5, "#b5d5f3"), (1, "#5fa4e6")]
        world("#9fcbff", "#e8dcf0", 1.15, sky, 0.45, in_reflections=True)

    plaster = material("#aab4d8" if dark else "#e9d6c6", 0.85)
    nodes = Nodes(plaster)
    nodes.bump(nodes.noise(9, 8), 0.12, 0.05)
    width, height, merlons = 5.2, 4.6, 7
    step = width / (2 * merlons - 1)
    outline = [(-width / 2, -0.6), (width / 2, -0.6)]
    for i in range(merlons):
        x = width / 2 - 2 * i * step
        if i:
            outline += [(x + step, height), (x, height)]
        outline += [(x, height + 0.55), (x - step, height + 0.55)]
    opening = [(-1.55, -0.3), *arc(0, 1.9, 1.55, 180, 0, 64), (1.55, -0.3)]
    for i in range(9):
        plate([outline, opening[::-1]], 0.32, 0.03, plaster, 3, XZ).location = (0, i * 2.6, 0)

    water = material("#050d22" if dark else "#123a5a", 0.03, IOR=1.33, Specular_IOR_Level=1.0)
    nodes = Nodes(water)
    nodes.bump(nodes.noise(1.6, 3, nodes.stretched((1, 0.35, 1))), 0.08, 0.1)
    # Far away it takes the colour of the sky, and the horizon goes.
    distance = nodes.add("CameraData").outputs["View Distance"]
    nodes.cover(nodes.smooth(distance, 25, 420), nodes.add("Emission", _0="#4a4590" if dark else "#ffcfa3"))
    mesh([(-900, -60, 0), (900, -60, 0), (900, 1500, 0), (-900, 1500, 0)], [(0, 1, 2, 3)], water)

    if dark:
        ball((-52, 560, 150), 14, emissive("#e9efff", 1.5))
        sun((0.62, 0.45, -0.5), 1.3, "#9db8ff", 2)
        for i in range(0, 9, 2):
            lamp = bpy.data.lights.new("lamp", "POINT")
            lamp.energy, lamp.color, lamp.shadow_soft_size = 70, color("#ffb066")[:3], 0.15
            item = link(bpy.data.objects.new("lamp", lamp))
            item.location, item.visible_glossy = (1.3, i * 2.6 + 1.3, 0.5), False
    else:
        ball((-52, 560, 72), 17, emissive("#fff1dc", 2.2))
        sun((0.8, -0.34, -0.36), 4.2, "#ffc890", 1.5)
    camera((-5.6, -14.2, 1.6), (-2.0, 2.5, 2.45), 34)
    return dict(exposure=0.5, soft=True) if dark else dict(exposure=0)


# --- Others -------------------------------------------------------------------------------


def blocks(dark):
    """A relief of cubes, with three that shine."""
    reset()
    random.seed(11)
    world("#16386e" if dark else "#dcecff", "#050b1a" if dark else "#8fb8e8", 0.35 if dark else 0.9)
    bpy.ops.mesh.primitive_cube_add(size=1)
    cube = bpy.context.object
    for vertex in cube.data.vertices:
        vertex.co = (vertex.co.x * 0.955, vertex.co.y * 0.955, vertex.co.z * 8 - 4)
    bevel(cube, 0.12, 6)
    plain = bpy.data.meshes.new_from_object(cube.evaluated_get(bpy.context.evaluated_depsgraph_get()))
    plain.shade_smooth()
    bpy.data.objects.remove(cube)
    shining = plain.copy()
    surface = material("#ffffff", 0.38, Coat_Weight=0.25, Coat_Roughness=0.2)
    light = emissive("#ffffff", 1.1 if dark else 1)
    for owner, name in ((surface, "Base_Color"), (light, "Emission_Color")):
        nodes = Nodes(owner)
        nodes.set(nodes.principled, **{name: nodes.add("ObjectInfo").outputs["Color"]})
    plain.materials.append(surface)
    shining.materials.append(light)

    if dark:
        tones = [(0, "#040b1c"), (0.4, "#0a2350"), (0.75, "#14509c"), (1, "#2f93e6")]
    else:
        tones = [(0, "#0c3f8c"), (0.35, "#1f7fd6"), (0.65, "#7cc4f8"), (1, "#f4faff")]
    heights = {}
    for i in range(-26, 27):
        for j in range(-26, 27):
            if abs(i - j) <= 32 and abs(i + j) <= 34:  # what is seen
                height = noise.fractal(Vector((i * 0.085 + 3.1, j * 0.085 - 1.2, 0.4)), 0.9, 2, 2) * 3.4
                heights[i, j] = height + 1.5 * math.sin((i - j) * 0.13 + 0.6) + random.uniform(-0.16, 0.16)

    def on_screen(cell):
        i, j = cell
        return (i - j) / 2**0.5, (i + j + 2 * heights[cell]) / 6**0.5

    lit = {min(heights, key=lambda cell: math.dist(on_screen(cell), place)) for place in ((-5.6, 1.6), (-1.9, 3.6), (5.9, -1.9))}
    for (i, j), height in heights.items():
        item = link(bpy.data.objects.new("block", shining if (i, j) in lit else plain))
        item.location = (i, j, height)
        if (i, j) in lit:
            item.color = color("#3fbcff" if dark else "#ffb35c")
        else:
            item.color = ramp(tones, (height + 2.6) / 5.2 + random.uniform(-0.05, 0.05))
    if dark:
        sun((0.7, 0.35, -0.45), 2.6, "#7fb4ff", 4)
        area((0, 0, 30), (0, 0, 0), 30, 1200, "#2c5fd0")
    else:
        sun((0.8, 0.25, -0.42), 4.2, "#fff0dd", 3)
    camera((-24, -24, 24), (0, 0, 0), width=21)
    return dict(exposure=0.95, soft=True) if dark else dict(exposure=-0.25)


def emblem(dark):
    """The logo in frosted glass."""
    reset()
    if dark:
        world("#0a1a38", "#02060f", 0.6, [(0, "#040a18"), (1, "#0b2350")])
    else:
        world("#ffffff", "#cfe4fa", 1.0, [(0, "#b9d8f8"), (1, "#eaf4ff")])

    # The floor bends up into the wall. Only the floor shines.
    vertices, faces, steps = [], [], 48
    for n in range(steps + 1):
        t = n / steps
        if t < 0.4:
            y, z = -14 + t / 0.4 * 20, -3.72
        elif t < 0.7:
            angle = (t - 0.4) / 0.3 * math.pi / 2
            y, z = 6 + 6 * math.sin(angle), 2.28 - 6 * math.cos(angle)
        else:
            y, z = 12, 2.28 + (t - 0.7) / 0.3 * 24
        vertices += [(-60, y, z), (60, y, z)]
        if n:
            k = 2 * n
            faces.append((k - 2, k - 1, k + 1, k))
    studio = material("#0b2a5c" if dark else "#cfe5fb", 0.55 if dark else 0.6, Coat_Roughness=0.12)
    nodes = Nodes(studio)
    flat = nodes.smooth(nodes.separate(nodes.add("NewGeometry").outputs["Normal"])[2], 0.93, 1, 0, 0.5)
    nodes.set(nodes.principled, Coat_Weight=flat, Specular_IOR_Level=flat)
    mesh(vertices, faces, studio, smooth=True)

    tints = ("#5fc8ff", "#1c6fd0") if dark else ("#8fdcff", "#2f8fe6")
    for right, tint, y in ((False, tints[0], -0.75), (True, tints[1], 0.75)):
        glass = material(tint, 0.16, Transmission_Weight=1.0, IOR=1.45, Coat_Weight=0.6, Coat_Roughness=0.03)
        plate([logo_half(right)], 0.42, 0.16, glass, 10, XZ).location = (0, y, 0)

    if dark:
        area((-9, -5, 14), (0, 0, 0), 8, 1300, "#9fdcff")
        area((10, 2, 5), (0, 0, 0), 4, 1600, "#3b7bff")
        area((0, 9, 1.5), (0, 0, 0), 16, 900, "#2f9bff", 9, reflected=False)
        area((3, -9, -2), (0, 0, -1), 4, 120, "#b48cff", reflected=False)
    else:
        area((-7, -6, 15), (0, 0, 0), 9, 1500, "#ffffff")
        area((9, 5, 6), (0, 0, 0), 6, 900, "#bfe0ff", reflected=False)
        area((0, 9, 1), (0, 0, 0), 12, 700, "#ffffff", 7, reflected=False)
    camera((-9.5, -25, 3.4), (0, 0, -0.35), 54)
    return dict(exposure=0.4, soft=True) if dark else dict(exposure=0.35)


def feather(seed):
    """1 long, along Y, with its position across and along as texture coordinates."""
    across, along = 40, 90
    vertices, faces, places = [], [], []
    for j in range(along + 1):
        t = math.sin(j / along * math.pi / 2)
        if t < 0.62:
            half = 0.30 * (0.45 + 0.55 * (t / 0.62) ** 0.8)
        else:
            half = 0.30 * math.sqrt(max(0, 1 - ((t - 0.62) / 0.38) ** 2.3))
        for i in range(across + 1):
            s = i / across * 2 - 1
            worn = abs(s) ** 6 * 0.035 * noise.noise(Vector((t * 9, s, seed * 3.7)))
            x = s * half * (1 + worn * 3)
            shaft = 0.010 * max(0, 1 - abs(x) / 0.012)
            vertices.append((x, t, shaft - 0.07 * t * t - x * x / 3))
            places.append((s, t))
    for j in range(along):
        for i in range(across):
            a = j * (across + 1) + i
            faces.append((a, a + 1, a + across + 2, a + across + 1))
    data = bpy.data.meshes.new("feather")
    data.from_pydata(vertices, [], faces)
    layer = data.uv_layers.new(name="uv")
    for corner in data.loops:
        layer.data[corner.index].uv = places[corner.vertex_index]
    data.shade_smooth()
    return data


def plumage(dark):
    """The feathers of a wing: small above and long below."""
    reset()
    random.seed(8)
    surface = material("#ffffff", 0.36, Coat_Weight=0.15, Coat_Roughness=0.3)
    nodes = Nodes(surface)
    nodes.set(nodes.principled, **({"Metallic": 0.55} if dark else {"Sheen_Weight": 0.3}))
    place = nodes.add("UVMap").outputs[0]
    across, along = nodes.separate(place)[:2]
    across = nodes.math("ABSOLUTE", across)
    wobble = nodes.math("MULTIPLY", nodes.noise(5, 2, place), 0.02)
    barbs = nodes.math("ADD", nodes.math("SUBTRACT", along, nodes.math("MULTIPLY", across, 0.24)), wobble)
    nodes.bump(nodes.math("SINE", nodes.math("MULTIPLY", barbs, 620.0)), 0.35, 0.004)
    own = nodes.add("ObjectInfo").outputs["Color"]
    other = nodes.add("HueSaturation", Color=own, Value=0.16 if dark else 1.15, Saturation=1.35 if dark else 0.55).outputs[0]
    tip = nodes.smooth(nodes.math("ADD", along, nodes.math("MULTIPLY", across, 0.12)), 0.35 if dark else 0.25, 1)
    vane = nodes.mix(tip, other, own) if dark else nodes.mix(tip, own, other)
    shaft = nodes.mix(nodes.linear(across, 0.02, 0.05), "#0b1430" if dark else "#f3f8ff", vane)
    nodes.set(nodes.principled, Base_Color=shaft)
    shapes = [feather(seed) for seed in range(6)]
    for shape in shapes:
        shape.materials.append(surface)

    if dark:
        tones = ["#1b2f9a", "#1769d6", "#12a5e0", "#17c6c0", "#6a45d8"]
    else:
        tones = ["#0a4fb8", "#1f86e4", "#3fa2f2", "#7cc4fa", "#c4e4ff"]
    tones = [(i / 4, tone) for i, tone in enumerate(tones)]
    y, row = 9.5, 0
    while y > -11:
        down = (9.5 - y) / 20.5
        size = 1.25 + 3.1 * down
        count = int(34 / (size * 0.40))
        for i in range(-count // 2, count // 2 + 1):
            x = (i + (row % 2) * 0.5) * size * 0.40
            item = link(bpy.data.objects.new("feather", random.choice(shapes)))
            drop = 0.0108 * x * x * (1 if x < 0 else 0.7)
            height = 0.9 * math.sin(x * 0.16 + 0.5) + 0.15 * math.sin(y * 0.35 + x * 0.2)
            item.location = (x, y - drop + random.uniform(-0.05, 0.05) * size, height + random.uniform(0, 0.03))
            turn = 180 - x * 1.9 + random.uniform(-1.5, 1.5)
            lift = 15 + random.uniform(-1.2, 1.2)
            item.rotation_euler = [math.radians(angle) for angle in (lift, 5 + random.uniform(-1.5, 1.5), turn)]
            item.scale = (size * 1.12, size, size)
            item.color = ramp(tones, 0.5 + 0.42 * math.sin(x * 0.13 + down * 3.2 - 0.4) + random.uniform(-0.05, 0.05))
        y -= size * 0.36
        row += 1

    if dark:
        world("#1c3f86", "#02040c", 0.3)
        area((-14, 8, 9), (0, 0, 0), 7, 2600, "#bfe2ff")
        area((14, -4, 7), (2, 0, 0), 6, 1300, "#8a6bff")
        area((0, -14, 6), (0, 0, 0), 6, 500, "#35e0e0")
    else:
        world("#ffffff", "#a9ccf0", 0.55)
        area((-14, 10, 8), (0, 0, 0), 5, 3000, "#fff6ea")
        area((14, -6, 10), (0, 0, 0), 9, 300, "#cfe4ff")
    camera((0, -3, 24), (0, -0.6, 0), 48).rotation_euler.rotate_axis("Z", math.radians(-24))
    return dict(exposure=-0.55, soft=True) if dark else dict(exposure=-0.12)


SCENES = {scene.__name__: scene for scene in (ribbons, layers, mosaic, facets, battlements, arches, blocks, emblem, plumage)}
LOGO = {"ribbons", "layers", "mosaic", "facets", "dna"}
