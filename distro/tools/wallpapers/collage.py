"""The scenes full of pieces: a ribbon, or a helix of two, over a board with large and small shapes.

The helix comes in two ways: straight, and going up and down to draw the M.
"""

import math
import random

import bpy
from mathutils import Matrix, Vector
from shapely import affinity
from shapely.geometry import Point, Polygon, box
from shapely.ops import unary_union

from blender import (
    Nodes, area, ball, bevel, boxes, camera, color, link, material, mesh, paint, painted, plate, ramp, reset, sun, thicken, world,
)  # fmt: skip
from scenes import ribbon

# floor and quiet are gradients, for what stays behind; the letters are the strong colours.
PALETTES = {
    ("blue", False): dict(
        floor=[(0, "#8cc4fb"), (0.45, "#cfe4fd"), (1, "#d9d0fb")],
        quiet=[(0, "#8cc4fb"), (0.45, "#cfe4fd"), (1, "#d9d0fb")],
        a="#ff9a78", b="#4fb0f8", c="#8fa0f8", d="#c8b4fa", e="#ffffff", f="#ffc79a", g="#f0a4cc",
    ),
    ("blue", True): dict(
        floor=[(0, "#0a2c74"), (0.5, "#152a84"), (1, "#40246e")],
        quiet=[(0, "#0c3f9e"), (0.18, "#1f6ad6"), (0.34, "#143f9c"), (0.5, "#3a5fd0"), (0.64, "#2a2f8e"), (0.8, "#5a4cc4"), (1, "#7a3a9c")],
        a="#ff8250", b="#48b8ff", c="#6a50d8", d="#8a5cd8", e="#6f9cf0", f="#ff9c5c", g="#d0588c",
    ),
    ("green", False): dict(
        floor=[(0, "#9be3dc"), (0.5, "#d3eefa"), (1, "#d6d3fc")],
        quiet=[(0, "#9be3dc"), (0.5, "#d3eefa"), (1, "#d6d3fc")],
        a="#ffd27a", b="#35b4e6", c="#4fd0b4", d="#a9a4fb", e="#ffffff", f="#b6f5c8", g="#7fe0f2",
    ),
    ("green", True): dict(
        floor=[(0, "#05404a"), (0.5, "#0b3266"), (1, "#282070")],
        quiet=[(0, "#0a5f66"), (0.18, "#17918c"), (0.34, "#0d5470"), (0.5, "#1f74b0"), (0.64, "#123f80"), (0.8, "#4450bc"), (1, "#5a3fb0")],
        a="#ffb84a", b="#22a8dc", c="#1fb08c", d="#6a5be0", e="#5fc8d8", f="#5fd39a", g="#2f8fd0",
    ),
}  # fmt: skip
FLOOR = -1.4


# --- Pieces -------------------------------------------------------------------------------


def disc(x, y, radius):
    return Point(x, y).buffer(radius, quad_segs=72)


def around(x, y, z, radius, count, start=0, end=360):
    """Places in a circle, or in a part of it."""
    angles = (math.radians(start + (end - start) * i / count) for i in range(count))
    return [(x + radius * math.cos(a), y + radius * math.sin(a), z) for a in angles]


def placed(shape, x, y, turn=0):
    return affinity.translate(affinity.rotate(shape, turn, origin=(0, 0)), x, y)


def blunt(shape, radius=0.09):
    """Without sharp tips: the rounded edge of a solid piece would come out inside out there."""
    return shape.buffer(-radius).buffer(radius, quad_segs=8).simplify(0.001)


class Pieces:
    """What lies on the board. A tone is a number, for a quiet colour, or a letter, for a strong one."""

    def __init__(self, dark, palette, floor=FLOOR):
        self.dark, self.palette, self.surfaces = dark, PALETTES[palette, dark], {}
        surface = material("#ffffff", 0.45, Coat_Weight=0.2, Coat_Roughness=0.2)
        nodes = Nodes(surface)
        x, y, _ = nodes.separate(nodes.coordinates())
        across = nodes.math("SUBTRACT", nodes.math("MULTIPLY", x, 0.045), nodes.math("MULTIPLY", y, 0.04))
        nodes.set(nodes.principled, Base_Color=nodes.gradient(nodes.math("ADD", 0.5, across), self.palette["floor"]))
        mesh([(-30, -20, floor), (30, -20, floor), (30, 22, floor), (-30, 22, floor)], [(0, 1, 2, 3)], surface)

    def surface(self, tone, roughness=0.42):
        if (tone, roughness) not in self.surfaces:
            value = color(self.palette[tone]) if isinstance(tone, str) else ramp(self.palette["quiet"], tone)
            result = material("#ffffff", roughness, Coat_Weight=0.3, Coat_Roughness=0.15)
            nodes = Nodes(result)
            nodes.set(nodes.principled, Base_Color=value)
            if self.dark and tone in ("a", "b", "f"):
                nodes.set(nodes.principled, Emission_Color=value, Emission_Strength=0.22)
            self.surfaces[tone, roughness] = result
        return self.surfaces[tone, roughness]

    def flat(self, shape, bottom, top, tone, rounded=0.05):
        """A drawing with thickness, from bottom to top."""
        half = (top - bottom) / 2
        rounded = min(rounded, half * 0.9)
        for part in getattr(shape, "geoms", [shape]):
            if part.geom_type == "Polygon" and not part.is_empty:
                outlines = [part.exterior.coords[:-1], *(hole.coords[:-1] for hole in part.interiors)]
                plate(outlines, half - rounded, rounded, self.surface(tone), 4).location = (0, 0, bottom + half)

    def disc(self, x, y, radius, bottom, top, tone, hole=0):
        self.flat(disc(x, y, radius).difference(disc(x, y, hole)) if hole else disc(x, y, radius), bottom, top, tone)

    def ball(self, x, y, z, radius, tone):
        ball((x, y, z), radius, self.surface(tone, 0.28), 96 if radius > 0.3 else 48)

    def balls(self, places, radius, tone):
        """Many small ones, that share their mesh."""
        bpy.ops.mesh.primitive_uv_sphere_add(segments=48, ring_count=24, radius=radius)
        first = bpy.context.object
        first.data.shade_smooth()
        first.data.materials.append(self.surface(tone, 0.3))
        for place in places:
            link(bpy.data.objects.new("ball", first.data)).location = place
        bpy.data.objects.remove(first)

    def ring(self, x, y, z, radius, thickness, tone, facing=(0, 0, 1)):
        bpy.ops.mesh.primitive_torus_add(major_radius=radius, minor_radius=thickness, major_segments=240, minor_segments=40, location=(x, y, z))
        item = bpy.context.object
        item.data.materials.append(self.surface(tone, 0.3))
        item.data.shade_smooth()
        item.rotation_euler = Vector(facing).to_track_quat("Z", "Y").to_euler()

    def wire(self, points, thickness, tone):
        curve = bpy.data.curves.new("wire", "CURVE")
        curve.dimensions, curve.bevel_depth, curve.bevel_resolution, curve.use_fill_caps = "3D", thickness, 8, True
        spline = curve.splines.new("NURBS")
        spline.points.add(len(points) - 1)
        spline.use_endpoint_u, spline.order_u, spline.resolution_u = True, 4, 48
        for point, place in zip(spline.points, points):
            point.co = (*place, 1)
        curve.materials.append(self.surface(tone, 0.3))
        link(bpy.data.objects.new("wire", curve))

    def rod(self, start, end, thickness, tone):
        start, end = Vector(start), Vector(end)
        self.wire([tuple(start.lerp(end, t)) for t in (0, 1 / 3, 2 / 3, 1)], thickness, tone)

    def capsule(self, x, y, z, length, radius, tone, turn=0):
        half = Vector((math.cos(math.radians(turn)), math.sin(math.radians(turn)), 0)) * length / 2
        ends = Vector((x, y, z)) - half, Vector((x, y, z)) + half
        self.rod(*ends, radius, tone)
        for end in ends:
            self.ball(*end, radius, tone)

    def rainbow(self, x, y, bottom, step, rings, turn=0):
        """Half rings one inside another, each a step higher: (radius, tone), from the largest."""
        half = box(-20, 0, 20, 20)
        for i, (radius, tone) in enumerate(rings):
            shape = disc(0, 0, radius).intersection(half)
            if i + 1 < len(rings):
                shape = shape.difference(disc(0, 0, rings[i + 1][0] + 0.03))
            self.flat(placed(blunt(shape), x, y, turn), bottom, bottom + step * (i + 1), tone)

    def bars(self, x, y, wide, high, bottom, count, tone):
        size = wide / count
        for i in range(count):
            left = x - wide / 2 + i * size
            self.flat(box(left + 0.015, y - high / 2, left + size - 0.015, y + high / 2), bottom, bottom + size * 0.62, tone, size * 0.3)

    def holes(self, x, y, wide, high, columns, rows):
        """Where those of board() are."""
        return {
            (i, j): (x - wide / 2 + wide * (i + 1) / (columns + 1), y - high / 2 + high * (j + 1) / (rows + 1))
            for i in range(columns) for j in range(rows)
        }  # fmt: skip

    def board(self, x, y, wide, high, columns, rows, radius, bottom, top, tone, corner=0.3):
        shape = box(x - wide / 2, y - high / 2, x + wide / 2, y + high / 2).buffer(-corner).buffer(corner, quad_segs=24)
        holes = [Point(place).buffer(radius, quad_segs=16) for place in self.holes(x, y, wide, high, columns, rows).values()]
        self.flat(shape.difference(unary_union(holes)), bottom, top, tone, 0.035)

    def stairs(self, x, y, wide, high, bottom, count, tones, turn=0):
        for i in range(count):
            left = -wide / 2 + wide * i / count
            step = box(left, -high / 2, left + wide / count - 0.012, high / 2)
            self.flat(placed(step, x, y, turn), bottom, bottom + 0.17 * (i + 1), tones[i % len(tones)], 0.03)

    def wall(self, left, right, top, size, bottom, height, tone):
        """What the desktop is called after: each of the solid parts above is a merlon."""
        starts, x = [], right - size
        while x > left - size:
            starts.append(x)
            x -= size * 1.8
        shape = unary_union([box(left, -9, right, top), *(box(x, top - 0.1, x + size, top + size * 0.75) for x in starts)])
        shape = shape.buffer(-0.07).buffer(0.14, quad_segs=8).buffer(-0.07, quad_segs=8)
        half, y = size * 0.2, top - 0.62
        for x in starts:
            middle = x + size / 2
            shape = shape.difference(box(middle - half, y - 0.2, middle + half, y).union(Point(middle, y).buffer(half, quad_segs=24)))
        self.flat(shape, bottom, bottom + height, tone)

    def hexagons(self, x, y, side, cells):
        """Columns of a honeycomb: (column, row, height, tone)."""
        for i, j, height, tone in cells:
            middle = (x + i * 1.5 * side, y + (j + (i % 2) / 2) * side * 3**0.5, 0)
            corners = [corner[:2] for corner in around(*middle, side - 0.03, 6)]
            self.flat(Polygon(corners).buffer(-0.05).buffer(0.05, quad_segs=6), FLOOR, FLOOR + height, tone, 0.04)

    def quarters(self, x, y, side, bottom, cells):
        """Tiles with a quarter of a circle: (column, row, corner of the circle, tone of the tile, tone of the circle)."""
        for i, j, corner, tile, circle in cells:
            left, low = x + i * side, y + j * side
            cell = box(left, low, left + side, low + side).buffer(-0.02, join_style=2)
            middle = left + (side if corner in (1, 2) else 0), low + (side if corner in (2, 3) else 0)
            self.flat(cell, bottom, bottom + 0.14, tile, 0.03)
            self.flat(blunt(disc(*middle, side * 0.92).intersection(cell)), bottom + 0.1, bottom + 0.3, circle, 0.04)

    def cross(self, x, y, size, bottom, top, tone, turn):
        shape = box(-size, -size / 3, size, size / 3).union(box(-size / 3, -size, size / 3, size))
        self.flat(placed(shape, x, y, turn), bottom, top, tone, 0.03)

    def molecule(self, atoms, bonds, thickness):
        """Atoms are (x, y, z, radius, tone), and bonds pairs of them."""
        for a, b in bonds:
            self.rod(atoms[a][:3], atoms[b][:3], thickness, "e")
        for atom in atoms:
            self.ball(*atom)

    def benzene(self, x, y, side, radius):
        """A ring of six, with another three around."""
        ring = around(x, y, FLOOR + 0.55, side, 6, 30, 390)
        rest = [around(x, y, FLOOR + 0.4, side * 1.78, 6, 30, 390)[i] for i in (1, 3, 5)]
        atoms = [(*place, radius, "c") for place in ring] + [(*place, radius * 0.7, tone) for place, tone in zip(rest, "abg")]
        self.molecule(atoms, [(i, (i + 1) % 6) for i in range(6)] + [(1, 6), (3, 7), (5, 8)], radius / 4)

    def lens(self, x, y, z, radius, tint):
        surface = material(tint, 0.22, Transmission_Weight=1.0, IOR=1.2)
        plate([disc(x, y, radius).exterior.coords[:-1]], 0.09, 0.05, surface, 4).location = (0, 0, z)

    def cell(self, x, y, radius, nucleus, count, tones, seed):
        """What there is in a cell of that radius: its nucleus, a little to one side, and small balls that do not touch."""
        middle, chance, places = (x + radius * 0.14, y + radius * 0.08), random.Random(seed), []
        self.ball(*middle, FLOOR + 0.75, nucleus, "a")
        self.ring(*middle, FLOOR + 0.45, nucleus * 1.47, nucleus * 0.1, "e")
        while len(places) < count:
            angle, far = chance.uniform(0, 2 * math.pi), radius * 0.93 * math.sqrt(chance.random())
            place = x + far * math.cos(angle), y + far * math.sin(angle)
            if math.dist(place, middle) > nucleus * 1.76 and all(math.dist(place, other) > 0.27 for other in places):
                places.append(place)
        for i, (tone, size) in enumerate(zip(tones, (0.11, 0.13, 0.08, 0.10))):
            self.balls([(*place, FLOOR + 0.42) for place in places[i::4]], size, tone)


# --- The helix ----------------------------------------------------------------------------


def rounded_line(points, radii, step):
    """Places at even steps along straight stretches whose corners are rounded, each with its radius."""
    points = [Vector(point) for point in points]
    line = [points[0]]
    for before, corner, after, radius in zip(points, points[1:], points[2:], radii):
        back, ahead = (before - corner).normalized(), (after - corner).normalized()
        half = back.angle(ahead) / 2
        middle = corner + (back + ahead).normalized() * radius / math.sin(half)
        start, end = (corner + way * radius / math.tan(half) - middle for way in (back, ahead))
        first = math.atan2(start.y, start.x)
        turn = (math.atan2(end.y, end.x) - first + math.pi) % (2 * math.pi) - math.pi
        angles = (first + turn * i / 90 for i in range(91))
        line += [middle + Vector((math.cos(a), math.sin(a))) * radius for a in angles]
    line.append(points[-1])
    even, left = [], 0.0
    for a, b in zip(line, line[1:]):
        length = (b - a).length
        while left < length:
            even.append(a.lerp(b, left / length))
            left += step
        left -= length
    return even


def helix(dark, line, step, height, radius, pitch, width, phase, bar):
    """Two ribbons of paper round a line, and the pairs that join them: the genes of the desktop."""
    if dark:
        strands = (
            [(0, "#0a3f9c"), (0.35, "#2a86f0"), (0.65, "#3a50d8"), (1, "#7a4fd8")],
            [(0, "#7a3fc0"), (0.35, "#c0509c"), (0.65, "#e8604c"), (1, "#ffa060")],
        )
        pairs = "#4ab8f0", "#8f7cf0", "#f08a6c", "#d8609c"
    else:
        strands = (
            [(0, "#1f78e4"), (0.35, "#5cb8fa"), (0.65, "#6f8ff5"), (1, "#a08cf6")],
            [(0, "#b48cf2"), (0.35, "#f0a0d4"), (0.65, "#ff9484"), (1, "#ffbe8c")],
        )
        pairs = "#8fd8ff", "#c4b6ff", "#ffc4a4", "#ffb0cc"
    paper = painted(0.38, Sheen_Weight=0.15, Coat_Weight=0.2, Coat_Roughness=0.2)
    total = (len(line) - 1) * step

    def at(far):
        """The place on the line, its direction and what is at its side."""
        index = min(max(far / step, 0), len(line) - 1.001)
        whole = int(index)
        ends = max(whole - 3, 0), min(whole + 4, len(line) - 1)
        way = (line[ends[1]] - line[ends[0]]).normalized()
        place = line[whole].lerp(line[whole + 1], index - whole)
        return Vector((*place, height)), Vector((*way, 0)), Vector((-way.y, way.x, 0))

    def angle(far):
        return math.radians(phase) + 2 * math.pi * far / pitch

    def out(far, turn):
        return at(far)[2] * math.cos(turn) + Vector((0, 0, math.sin(turn)))

    rows, across = int(total / 0.04), 7
    for strand, shift in zip(strands, (0, math.pi)):
        vertices, faces, shades = [], [], []
        for i in range(rows + 1):
            far = total * i / rows
            for j in range(across):
                here = far + (j / (across - 1) - 0.5) * width
                vertices.append(at(here)[0] + out(here, angle(far) + shift) * radius)
            if i:
                k = across * i
                faces += [(k - across + j, k + j, k + j + 1, k - across + j + 1) for j in range(across - 1)]
                shades += [ramp(strand, far / total)] * (across - 1)
        item = mesh(vertices, faces, paper, smooth=True)
        paint(item, shades)
        bevel(thicken(item, 0.028 * radius, 0), 0.01 * radius, 2, only_sharp=40)

    surfaces = [material(value, 0.4, Coat_Weight=0.3, Coat_Roughness=0.2) for value in pairs]
    chance = random.Random(6)
    for i in range(int(total / pitch * 10)):
        far = pitch * i / 10
        place, way, _ = at(far)
        for turn, tone in zip((0, math.pi), chance.choice(((0, 2), (2, 0), (1, 3), (3, 1)))):
            up = out(far, angle(far) + turn)
            half = boxes([(-bar, bar, 0.045, radius - 0.055, -bar * 0.37, bar * 0.37)], surfaces[tone], bar * 0.27)
            half.matrix_world = Matrix.Translation(place) @ Matrix((way, up, way.cross(up))).transposed().to_4x4()


# --- Scenes -------------------------------------------------------------------------------


def develop(dark):
    if dark:
        world("#24509c", "#070d24", 0.5)
        area((-4, 10, 12), (2, 0, 0), 5, 2300, "#dbe6ff", reflected=False)
        area((-16, 7, 13), (-6, 0, 0), 6, 1000, "#a8c4ff", reflected=False)
        area((2, -9, 7), (0, 0, 0), 3, 160, "#b48cff", reflected=False)
        area((13, -5, 8), (4, -2, 0), 4, 700, "#ff9a70")
    else:
        world("#ffffff", "#cfe2fa", 0.75)
        sun((0.5, -0.55, -0.62), 2.5, "#fff0de", 5)
    camera((0, -5.5, 26), (0, -0.1, 1.5), 50)
    return dict(exposure=0.15 if dark else -0.05)


def folds(x, y, count, length, first, other):
    """A path that goes in one direction and another in turns, given in degrees."""
    path = [(x, y)]
    for i in range(count):
        angle = math.radians(other if i % 2 else first)
        path.append((path[-1][0] + math.cos(angle) * length, path[-1][1] + math.sin(angle) * length))
    return path


def cascade(dark):
    """A ribbon that falls on the right. On the left the colours are quiet, for the icons of the desktop."""
    reset()
    put, z = Pieces(dark, "blue"), FLOOR
    paper = painted(0.38, Sheen_Weight=0.15, Coat_Weight=0.2, Coat_Roughness=0.2)
    if dark:
        front = [
            ("#0a2f8a", "#1a74e0"), ("#3c98f0", "#1450b8"), ("#2c49c4", "#6b46c4"),
            ("#8d52c8", "#d0587c"), ("#e8693f", "#f5a06c"), ("#f2895c", "#c8452c"),
        ]  # fmt: skip
        back = [("#1f55b8", "#123a86"), ("#2a3f9c", "#4a48b8"), ("#5a3f9c", "#8a4a98")] * 2
    else:
        front = [
            ("#0b55cc", "#3aa4f6"), ("#8fd2ff", "#3f9af4"), ("#5f86f2", "#b09af6"),
            ("#dcb2f4", "#ff9f8a"), ("#ff8f6e", "#ffc79a"), ("#ffb48c", "#ff7d5c"),
        ]  # fmt: skip
        back = [("#ffffff", "#c6e2ff"), ("#a9d4ff", "#f2f8ff")] * 3
    ribbon(folds(9.6, 9.5, 6, 6.0, 210, -30), 0.75, 0.6, 0.12, back, paper)
    ribbon(folds(1.6, 9.6, 6, 6.6, -30, 210), 2.3, 1.5, 0.42, front, paper)

    # Above on the left, the great disc.
    x, y = -6.6, 3.0
    put.disc(x, y, 4.7, z, z + 0.25, 0.08)
    put.disc(x, y, 3.5, z + 0.2, z + 0.55, 0.32, hole=2.62)
    put.disc(x, y, 2.55, z + 0.2, z + 0.42, 0.18)
    put.disc(x, y, 1.75, z + 0.4, z + 0.85, 0.36)
    put.disc(x, y, 1.0, z + 0.8, z + 1.15, 0.05, hole=0.45)
    put.ball(x, y, z + 1.0, 0.34, "a")
    put.balls(around(x, y, z + 0.30, 4.1, 60), 0.085, 0.45)
    put.balls(around(x, y, z + 0.46, 2.15, 24, 100, 280), 0.07, 0.45)
    put.ball(*around(x, y, z + 0.75, 3.06, 1, -28)[0], 0.24, "b")
    put.ring(*around(x, y, z + 0.62, 3.06, 1, 205)[0], 0.27, 0.075, "e")
    # Below.
    put.wall(-13, -4.0, -3.75, 0.8, z, 0.5, 0.30)
    put.rainbow(-1.75, -5.35, z, 0.17, [(1.75, 0.55), (1.38, "e"), (1.0, "b"), (0.6, "a")])
    put.board(-4.55, -2.45, 1.75, 1.1, 5, 3, 0.09, z, z + 0.2, 0.55, corner=0.2)
    # In the middle.
    put.bars(-1.2, 4.3, 1.75, 2.3, z, 7, 0.62)
    put.disc(-0.6, 3.5, 0.66, z + 0.15, z + 0.5, "d")
    put.disc(-0.6, 3.5, 0.36, z + 0.45, z + 0.85, "e")
    put.rainbow(1.2, 5.4, z, 0.2, [(1.35, 0.7), (0.95, "g"), (0.5, "e")], 180)
    put.disc(1.6, 1.0, 2.35, z, z + 0.55, 0.62, hole=1.5)
    put.balls(around(1.6, 1.0, z + 0.56, 1.93, 40), 0.06, 0.85)
    put.ball(1.6, 1.0, z + 1.12, 1.1, "a")
    put.hexagons(-1.95, 0.35, 0.40, [(0, 0, 0.35, 0.45), (1, 0, 0.62, "c"), (0, 1, 0.8, 0.3), (1, 1, 0.3, "e"), (1, 2, 0.5, 0.55)])
    put.stairs(-2.5, -1.15, 2.2, 1.3, z, 5, [0.42, 0.5], 30)
    put.ball(-1.75, -0.72, z + 1.03, 0.2, "f")
    for i, (length, tone) in enumerate(((1.5, "g"), (2.1, "c"), (1.2, "e"))):
        put.capsule(0.75 + 0.15 * i, -2.55 - 0.42 * i, z + 0.18, length, 0.17, tone)
    put.lens(0.35, -2.55, z + 0.85, 0.72, "#a8c4ff" if dark else "#ffffff")
    # On the right, behind the ribbon.
    put.quarters(5.0, -5.8, 1.25, z, [
        (0, 0, 0, 0.8, "c"), (1, 0, 2, 0.95, "d"), (2, 0, 1, 0.85, "f"), (3, 0, 0, 0.95, "a"),
        (0, 1, 2, 0.95, "g"), (1, 1, 1, 0.8, "e"), (2, 1, 3, 0.9, "c"), (3, 1, 2, 0.8, "d"),
    ])  # fmt: skip
    put.disc(8.4, 0.6, 1.5, z, z + 0.4, 0.8, hole=0.95)
    put.disc(8.4, 0.6, 0.6, z, z + 0.9, "b")
    put.balls(around(8.4, 0.6, z + 0.42, 1.22, 26), 0.055, "e")
    put.bars(5.0, 4.3, 1.8, 2.6, z, 7, 0.8)
    # In the air: a ring round the ribbon, and what floats near.
    put.ring(4.45, 1.3, 2.62, 1.95, 0.17, "e", (0.70, -0.4, 0.6))
    put.ring(3.3, -1.1, 3.75, 0.36, 0.09, "b", (0.3, 0.2, 1))
    for place in ((8.1, 3.3, 2.6, 0.5, "a"), (7.25, 4.25, 2.4, 0.2, "b"), (8.75, 2.55, 2.5, 0.16, "g"), (6.2, -3.05, 3.9, 0.28, "e")):
        put.ball(*place)
    # The smallest.
    wire = [
        (-10, -0.9, 0.5),
        (-7.5, -2.3, 0.35),
        (-5.5, -2.9, 0.9),
        (-3.2, -2.9, 0.35),
        (-1.2, -2.2, 0.3),
        (0.4, -3.9, 0.5),
        (2, -3.6, 0.4),
        (4, -5.5, 0.3),
    ]
    put.wire([(x, y, z + up) for x, y, up in wire], 0.045, "e")
    for x, y, size, tone, turn in ((-2.75, 2.35, 0.2, "b", 20), (-8.6, -2.05, 0.2, 0.5, 45), (0.35, -1.55, 0.16, "a", 10)):
        put.cross(x, y, size, z, z + 0.2, tone, turn)
    put.ring(-6.4, -2.35, z + 0.08, 0.24, 0.07, "a")
    put.disc(-7.35, -2.75, 0.2, z, z + 0.25, "d")
    put.balls([(x, y, z + 0.13) for x, y in ((-3.75, -1.55), (1.0, -4.85), (-9.2, -2.75))], 0.13, "a")
    put.balls([(x, y, z + 0.09) for x, y in ((-4.25, -1.55), (-0.6, -0.6), (-2.75, -3.35), (1.35, -5.0), (0.55, 3.55))], 0.09, "e")
    put.balls([(x, y, z + 0.06) for x, y in ((-3.5, -1.85), (-0.35, -0.85), (0.75, -5.15), (0.3, 3.35), (-8.1, -2.5), (-2.5, -3.6))], 0.06, "b")
    return develop(dark)


def aurora(dark):
    """The M of the ribbons, over dunes, with a moon behind."""
    reset()
    put, z = Pieces(dark, "green", FLOOR - 0.3), FLOOR
    paper = painted(0.38, Sheen_Weight=0.15, Coat_Weight=0.2, Coat_Roughness=0.2)
    if dark:
        front = [
            ("#0a2f7a", "#1583c8"), ("#22b4c8", "#0a6f9a"), ("#0d8f86", "#2fc48a"),
            ("#5fd39a", "#1f9f9c"), ("#1d7fc4", "#5a55d0"), ("#7a5be0", "#3a34a8"),
        ]  # fmt: skip
        back = [("#1a6a86", "#0f4468"), ("#125078", "#2a8094")] * 4
    else:
        front = [
            ("#1573d8", "#38b2f0"), ("#7fe0f2", "#35b4e6"), ("#2fc0c4", "#8ff0c4"),
            ("#b6f5c8", "#4fd0b4"), ("#4fb4ee", "#8f9cf8"), ("#a9a4fb", "#6f7cf0"),
        ]  # fmt: skip
        back = [("#ffffff", "#c8f0f0"), ("#b4e6ee", "#f4fdff")] * 4
    ribbon(folds(-14, 3.0, 8, 7.0, -60, 60), 0.7, 0.5, 0.10, back, paper)
    ribbon(folds(-12, 3.35, 6, 8.0, -60, 60), 2.2, 1.6, 0.45, front, paper)

    for i, (middle, swing, often, start, tone) in enumerate(((-1.6, 0.8, 0.42, 0.3, 0.5), (-2.9, 0.6, 0.5, 1.9, 0.62), (-4.2, 0.5, 0.45, 3.4, 0.72))):
        edge = [(x / 16, middle + swing * math.sin(x / 16 * often + start)) for x in range(-360, 361)]
        put.flat(Polygon([*edge, (22.5, -20), (-22.5, -20)]), z - 0.3 + 0.2 * i, z - 0.05 + 0.2 * i, tone)
    sand = z + 0.35  # the top of the last dune
    # The moon.
    x, y = -1.75, 3.3
    put.disc(x, y, 2.9, z - 0.3, z, 0.2)
    put.disc(x, y, 2.25, z - 0.05, z + 0.3, 0.45, hole=1.45)
    put.ball(x, y, z + 0.75, 1.0, "a")
    put.balls(around(x, y, z + 0.02, 2.58, 54), 0.06, 0.6)
    put.balls(around(x, y, z + 0.32, 1.85, 20, 20, 200), 0.06, "e")
    put.ball(x + 2.0, y + 1.05, z + 0.6, 0.26, "b")
    put.ring(x - 2.05, y - 0.7, z + 0.42, 0.26, 0.07, "e")
    # Above, at the sides.
    put.disc(8.0, 4.3, 2.3, z - 0.3, z + 0.05, 0.85)
    put.disc(8.0, 4.3, 1.5, z, z + 0.35, 0.7)
    put.disc(8.0, 4.3, 0.75, z + 0.3, z + 0.75, "d")
    put.balls(around(8.0, 4.3, z + 0.07, 1.9, 40), 0.055, "e")
    put.bars(-8.7, 4.2, 2.6, 2.4, z - 0.3, 9, 0.12)
    put.disc(-7.9, 3.3, 0.6, z - 0.1, z + 0.3, "c")
    put.disc(-7.9, 3.3, 0.3, z + 0.25, z + 0.6, "e")
    # Under the tops of the M.
    put.hexagons(-6.35, -1.75, 0.36, [(0, 0, 0.5, "g"), (1, 0, 0.7, 0.4), (1, -1, 0.35, "e"), (2, 0, 0.45, "d")])
    put.disc(3.5, -0.45, 0.95, z - 0.1, z + 0.35, 0.55, hole=0.55)
    put.ball(3.5, -0.45, z + 0.35, 0.42, "d")
    put.balls(around(3.5, -0.45, z + 0.36, 0.75, 18), 0.045, "e")
    # On the sand.
    put.rainbow(-5.6, -4.75, sand - 0.15, 0.22, [(2.0, 0.5), (1.6, "e"), (1.2, "c"), (0.75, "a")])
    put.stairs(-8.6, -4.7, 1.8, 1.1, sand - 0.05, 5, [0.3, 0.45])
    put.ball(-7.95, -4.6, sand + 1.0, 0.2, "f")
    for i, (length, tone) in enumerate(((1.7, "f"), (2.3, "b"), (1.3, "e"))):
        put.capsule(-1.6 + 0.2 * i, -4.35 - 0.42 * i, sand + 0.2, length, 0.17, tone)
    put.wall(1.2, 5.6, -4.0, 0.62, z, 0.6, 0.85)
    put.quarters(7.0, -5.9, 1.1, sand - 0.04, [
        (0, 0, 0, 0.8, "c"), (1, 0, 2, 0.95, "d"), (2, 0, 1, 0.85, "f"), (0, 1, 2, 0.95, "b"), (1, 1, 1, 0.8, "e"), (2, 1, 3, 0.9, "c"),
    ])  # fmt: skip
    # The smallest, with the stars.
    wire = [(-11, 1.4, 0.3), (-8, 1.2, 0.3), (-4.6, 0.6, 0.5), (-1, -0.6, 0.4), (2.5, 0.8, 0.4), (6, 2.0, 0.5), (11, 1.2, 0.3)]
    put.wire([(x, y, z + up) for x, y, up in wire], 0.045, "e")
    for x, y, size, tone, turn in ((-4.2, 4.6, 0.2, "e", 15), (0.95, 4.85, 0.16, "a", 40), (6.0, 3.3, 0.2, "b", 20), (-9.0, 2.2, 0.16, "e", 30)):
        put.cross(x, y, size, z - 0.3, z - 0.08, tone, turn)
    put.cross(6.35, -4.35, 0.15, sand - 0.05, sand + 0.2, "a", 30)
    put.balls(
        [(x, y, z - 0.17) for x, y in ((-4.5, 3.9), (1.2, 2.2), (6.4, 4.0))]
        + [(x, y, sand + 0.12) for x, y in ((-3.6, -5.0), (0.45, -4.9), (6.2, -5.1))],
        0.13,
        "a",
    )
    put.balls(
        [(x, y, z - 0.21) for x, y in ((-4.2, 3.6), (1.5, 2.6), (5.9, 4.3), (-6.7, 5.0))]
        + [(x, y, sand + 0.08) for x, y in ((-3.3, -4.7), (0.7, -4.6), (5.95, -4.8))],
        0.09,
        "e",
    )
    return develop(dark)


def dna(dark, with_logo):
    """A helix over what there is in a laboratory. With the logo, it goes up and down as the M."""
    reset()
    put, z, step = Pieces(dark, "blue"), FLOOR, 0.02
    if with_logo:
        line = rounded_line([(-5.7, -8.5), (-5.0, 5.3), (0, -2.1), (5.0, 5.3), (5.7, -8.5)], (1.5, 1.2, 1.5), step)
        helix(dark, line, step, 1.1, 0.98, 3.7, 0.86, 40, 0.13)
        # The cell, in the notch.
        x, y = 0, 4.3
        put.disc(x, y, 2.9, z, z + 0.25, 0.4)
        put.disc(x, y, 2.35, z + 0.2, z + 0.65, 0.55, hole=2.0)
        put.disc(x, y, 1.95, z + 0.2, z + 0.35, 0.45)
        put.balls(around(x, y, z + 0.28, 2.62, 48), 0.065, 0.7)
        put.cell(x, y, 1.95, 0.7, 20, (0.2, "b", "e", "g"), 4)
        # A plate of wells, that says it again.
        plate_of_wells = 0, -3.7, 3.9, 2.3, 9, 5
        put.board(*plate_of_wells, 0.145, z, z + 0.5, 0.62)
        wells = put.holes(*plate_of_wells)
        for tone, places in (
            ("b", ((2, 0), (2, 1), (2, 2), (2, 3), (2, 4), (3, 3))),
            ("e", ((4, 2),)),
            ("a", ((5, 3), (6, 0), (6, 1), (6, 2), (6, 3), (6, 4))),
        ):
            put.balls([(*wells[place], z + 0.42) for place in places], 0.125, tone)
        # On the left.
        put.disc(-8.7, 3.6, 2.0, z, z + 0.25, 0.1)
        put.disc(-8.7, 3.6, 1.4, z + 0.2, z + 0.55, 0.3, hole=0.8)
        put.ball(-8.7, 3.6, z + 0.6, 0.5, "b")
        put.balls(around(-8.7, 3.6, z + 0.27, 1.7, 36), 0.055, "e")
        put.hexagons(
            -8.6, -0.35, 0.42, [(0, 0, 0.4, 0.3), (1, 0, 0.65, "b"), (0, 1, 0.3, 0.45), (1, -1, 0.3, "e"), (0, -1, 0.55, 0.35), (2, 0, 0.45, 0.2)]
        )
        put.rainbow(-8.3, -4.7, z, 0.17, [(1.5, 0.35), (1.15, "e"), (0.8, "c"), (0.45, "a")])
        put.bars(-2.9, -1.5, 1.3, 1.5, z, 6, 0.4)
        put.disc(-2.55, -1.95, 0.45, z + 0.1, z + 0.45, "d")
        put.disc(-2.55, -1.95, 0.22, z + 0.4, z + 0.7, "e")
        for i, (length, tone) in enumerate(((0.9, "g"), (1.3, "c"))):
            put.capsule(-3.1 + 0.1 * i, -3.5 - 0.36 * i, z + 0.17, length, 0.14, tone)
        # On the right.
        put.benzene(8.0, 2.7, 0.62, 0.2)
        put.disc(8.3, -1.0, 1.25, z, z + 0.35, 0.85, hole=0.8)
        put.ball(8.3, -1.0, z + 0.55, 0.55, "f")
        put.balls(around(8.3, -1.0, z + 0.37, 1.02, 24), 0.05, "e")
        put.stairs(8.5, -4.2, 1.9, 1.2, z, 5, [0.8, 0.9], -20)
        put.ball(9.1, -4.4, z + 1.03, 0.19, "a")
        put.molecule([(3.0, -1.5, z + 0.45, 0.34, "b"), (2.4, -2.0, z + 0.3, 0.2, "e"), (3.6, -1.95, z + 0.3, 0.2, "e")], [(0, 1), (0, 2)], 0.06)
        wire = [(-11, 1.6), (-8, 1.0), (-5, 1.6), (-2.6, 0.4), (0, 0.6), (3, 0.4), (5.5, 1.0), (8, 0.8), (11, 1.4)]
        crosses = (-6.9, 4.7, 0.17, "a", 20), (-7.6, -2.75, 0.18, "b", 40), (6.9, 4.6, 0.17, "b", 10), (3.3, -3.1, 0.17, "a", 30), (6.9, -2.9, 0.16, "e", 15), (-6.8, 2.1, 0.15, "e", 25)  # fmt: skip
        larger = (-7.2, 4.3), (-3.5, -4.75), (3.2, -4.6), (7.1, 0.15), (-9.4, -2.4), (9.3, 0.75)
        smaller = (-6.7, 4.35), (-3.2, -4.5), (3.5, -4.3), (7.35, 0.4), (-9.1, -2.6), (7.2, 4.35), (-1.6, -1.6)
    else:
        way = Vector((math.cos(math.radians(24)), math.sin(math.radians(24))))
        middle, reach = Vector((0.1, -0.05)), 15
        line = [middle + way * (i * step - reach) for i in range(int(2 * reach / step) + 1)]
        helix(dark, line, step, 3.3, 2.2, 7.8, 1.5, 47.7, 0.17)
        # A cell, above on the left.
        x, y = -6.0, 3.6
        put.disc(x, y, 3.7, z, z + 0.25, 0.1)
        put.disc(x, y, 3.0, z + 0.2, z + 0.7, 0.34, hole=2.6)
        put.disc(x, y, 2.55, z + 0.2, z + 0.35, 0.16)
        put.balls(around(x, y, z + 0.28, 3.35, 56), 0.075, 0.45)
        put.cell(x, y, 2.55, 0.85, 34, (0.45, "b", "e", "g"), 12)
        put.bars(-0.9, 4.55, 2.2, 2.0, z, 8, 0.55)
        put.disc(-0.35, 3.85, 0.6, z + 0.15, z + 0.5, "d")
        put.disc(-0.35, 3.85, 0.3, z + 0.45, z + 0.85, "e")
        # A plate of wells, below on the right.
        plate_of_wells = 5.9, -3.55, 4.4, 2.9, 7, 4
        put.board(*plate_of_wells, 0.2, z, z + 0.55, 0.75)
        wells = put.holes(*plate_of_wells)
        for tone, places in (
            ("a", ((0, 3), (3, 2), (5, 0))),
            ("b", ((1, 1), (4, 3), (6, 2))),
            ("g", ((2, 0), (5, 2), (0, 1))),
            ("e", ((2, 3), (6, 0), (3, 1))),
        ):
            put.balls([(*wells[place], z + 0.42) for place in places], 0.17, tone)
        put.benzene(0.9, -3.7, 0.78, 0.24)
        put.molecule([(8.6, 0.55, z + 0.5, 0.42, "b"), (7.75, 0.0, z + 0.35, 0.24, "e"), (9.2, -0.35, z + 0.35, 0.24, "e")], [(0, 1), (0, 2)], 0.07)
        put.rainbow(-3.4, -5.4, z, 0.17, [(1.7, 0.55), (1.32, "e"), (0.95, "c"), (0.55, "a")])
        put.disc(3.0, -1.55, 0.8, z, z + 0.4, 0.65, hole=0.45)
        put.ball(3.0, -1.55, z + 0.35, 0.34, "f")
        put.disc(3.0, -4.6, 0.55, z, z + 0.5, "d")
        put.disc(3.0, -4.6, 0.28, z + 0.45, z + 0.8, "e")
        for i, (length, tone) in enumerate(((1.1, "g"), (1.5, "c"))):
            put.capsule(5.2 + 0.15 * i, -1.0 - 0.38 * i, z + 0.18, length, 0.15, tone)
        wire = [(-11, 0.8), (-8, 0.2), (-5, -1), (-1, -2.4), (2, -2.6), (4, -0.4), (7, 1.2), (11, -1.4)]
        crosses = (-1.3, -3.2, 0.2, "a", 40), (6.9, -0.7, 0.17, 0.6, 10), (-9.2, -0.4, 0.18, 0.5, 30), (1.0, 5.0, 0.16, "a", 15)
        larger = (-2.0, 3.0), (-1.0, -4.9), (2.1, -5.1), (8.7, -1.6), (-8.0, -4.9)
        smaller = (-0.75, -4.6), (1.9, -2.6), (8.4, -1.35), (0.7, 4.6), (-1.6, -2.6)
    put.wire([(x, y, z + 0.3) for x, y in wire], 0.042, "e")
    for x, y, size, tone, turn in crosses:
        put.cross(x, y, size, z, z + 0.22, tone, turn)
    put.balls([(x, y, z + 0.12) for x, y in larger], 0.12, "a")
    put.balls([(x, y, z + 0.08) for x, y in smaller], 0.085, "e")
    return develop(dark)


COLLAGES = {scene.__name__: scene for scene in (cascade, aurora, dna)}
