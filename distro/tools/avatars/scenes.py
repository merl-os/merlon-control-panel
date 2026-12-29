"""The drawings beside each page of the first boot assistant, made of the same material as the avatars."""

from animals import blackbird, eyes
from toys import *

SCENES = {}

BLUE, VIOLET, PINK, ORANGE = "#3f8cff", "#7d6bf2", "#f29ac8", "#ff9560"
WHITE, NIGHT = "#f7f9ff", "#1b2440"


def scene(build):
    SCENES[build.__name__] = build
    return build


@scene
def language():
    """Two speech bubbles."""

    def bubble(paint_, at, size, tail):
        x, y, z = at
        box(paint_, at, size, round_=0.32)
        cone(paint_, (x + tail * size[0] * 0.26, y, z - size[2] * 0.56), 0.02, 0.3, 0.5, (0, tail * -24, 0), flat=0.6, round_=0.02)

    bubble(paint(BLUE), (-0.38, 0.35, 0.5), (1.95, 0.5, 1.4), -1)
    bubble(paint(ORANGE), (0.5, -0.35, -0.5), (1.75, 0.5, 1.2), 1)
    white = paint(WHITE)
    # An A and a wavy line: any language.
    tube(white, [(-0.8, 0.05, 0.12), (-0.42, 0.05, 0.92)], 0.075)
    tube(white, [(-0.42, 0.05, 0.92), (-0.04, 0.05, 0.12)], 0.075)
    tube(white, [(-0.66, 0.05, 0.38), (-0.18, 0.05, 0.38)], 0.065)
    for i in range(3):
        ball(white, (0.1 + i * 0.4, -0.63, -0.5), 0.125)


@scene
def region():
    """A globe with a pin."""
    sea, land = paint(BLUE, rough=0.25, coat=0.8), paint("#6fd18b")
    ball(sea, (0, 0, -0.05), 1.12)
    for lon, lat, size in ((-38, 30, 0.42), (-20, 8, 0.3), (-28, -28, 0.34), (28, 38, 0.36), (42, 12, 0.4), (30, -20, 0.26), (8, 62, 0.24), (62, -34, 0.22)):
        a, b = math.radians(lon), math.radians(lat)
        place = (1.0 * math.sin(a) * math.cos(b), -1.0 * math.cos(a) * math.cos(b), -0.05 + 1.0 * math.sin(b))
        ball(land, place, (size, 0.2, size * 0.85), (-lat, 0, lon))
    ring(paint(WHITE), (0, 0, -0.05), 1.42, 0.05, (74, 18, 0))
    pin = paint("#ff5a6a", rough=0.25, coat=0.8)
    cone(pin, (0.32, -1.12, 0.52), 0.02, 0.3, 0.62, (12, 0, 0), round_=0.02)
    ball(pin, (0.32, -1.19, 0.9), 0.33)
    ball(paint(WHITE), (0.32, -1.46, 0.95), (0.14, 0.09, 0.14))


@scene
def keyboard():
    # Lying down and turned towards the camera.
    base, turn = paint(WHITE), (38, 0, 0)
    frame = Matrix.Rotation(math.radians(38), 3, "X")
    box(base, (0, 0, 0), (3.0, 1.5, 0.3), turn, 0.14)
    tints = {(0, 0): ORANGE, (2, 6): BLUE, (1, 4): VIOLET, (0, 5): PINK}
    for row in range(3):
        for column in range(7):
            at = frame @ Vector((-1.17 + column * 0.39, 0.44 - row * 0.37, 0.2))
            box(paint(tints.get((row, column), "#dfe6f7")), at, (0.32, 0.3, 0.2), turn, 0.07)
    at = frame @ Vector((0, -0.62, 0.2))
    box(paint("#dfe6f7"), at, (1.5, 0.16, 0.18), turn, 0.07)


@scene
def network():
    """The waves of a wireless network over a small device."""
    box(paint(WHITE), (0, 0, -1.05), (1.9, 0.9, 0.42), round_=0.18)
    for i in range(3):
        ball(paint("#46e08c", glow=2) if i == 0 else paint("#c6d0e6"), (-0.6 + i * 0.24, -0.46, -1.05), 0.055)
    for i, tint in enumerate((ORANGE, VIOLET, BLUE)):
        radius = 0.42 + i * 0.44
        points = [(math.sin(math.radians(a)) * radius, 0, -0.42 + math.cos(math.radians(a)) * radius) for a in range(-46, 47, 8)]
        tube(paint(tint), points, 0.125)
    ball(paint(PINK), (0, 0, -0.42), 0.17)


@scene
def computer():
    """A laptop with a face."""
    box(paint(WHITE), (0, 0.2, 0.25), (2.5, 0.16, 1.7), (-8, 0, 0), 0.08)
    screen = box(paint(BLUE, rough=0.15, coat=1), (0, 0.1, 0.25), (2.26, 0.08, 1.46), (-8, 0, 0), 0.05)
    assert screen
    for side in (-1, 1):
        ball(paint(WHITE, glow=0.6), (side * 0.36, 0.02, 0.4), (0.1, 0.05, 0.15))
    tube(paint(WHITE, glow=0.6), [(-0.26, 0.0, 0.05), (-0.12, 0.0, -0.09), (0.12, 0.0, -0.09), (0.26, 0.0, 0.05)], 0.045)
    box(paint("#e6ebf7"), (0, -0.55, -0.72), (2.8, 1.5, 0.16), (10, 0, 0), 0.07)
    box(paint("#c3cce0"), (0, -0.4, -0.63), (2.3, 0.62, 0.06), (10, 0, 0), 0.03)
    box(paint("#d3dbeb"), (0, -1.02, -0.73), (0.8, 0.34, 0.05), (10, 0, 0), 0.02)


@scene
def account():
    """An identity card."""
    turn = (0, 0, 14)
    frame = Matrix.Rotation(math.radians(14), 3, "Z")

    def on(x, z, y=-0.14):
        return frame @ Vector((x, y, z))

    box(paint(WHITE), (0, 0, -0.1), (2.7, 0.2, 1.75), turn, 0.09)
    box(paint(VIOLET), on(0, 0.62, -0.02), (2.7, 0.21, 0.32), turn, 0.09)
    box(paint(BLUE), on(-0.72, -0.27), (0.86, 0.08, 0.92), turn, 0.05)
    ball(paint(WHITE), on(-0.72, -0.12, -0.22), (0.2, 0.12, 0.2))
    ball(paint(WHITE), on(-0.72, -0.55, -0.2), (0.32, 0.12, 0.19))
    for z, wide, tint in ((0.02, 1.15, "#9fb0d6"), (-0.27, 0.9, "#cdd7ec"), (-0.55, 1.02, "#cdd7ec")):
        box(paint(tint), on(0.4 - (1.15 - wide) / 2, z, -0.12), (wide, 0.06, 0.13), turn, 0.03)
    ring(paint(ORANGE), (0, 0, 1.1), 0.2, 0.07, (90, 0, 14))
    tube(paint(ORANGE), [(-0.12, 0.05, 1.26), (-0.5, 0.2, 1.7), (-0.55, 0.3, 2.15), (0, 0.35, 2.3)], 0.06)
    tube(paint(ORANGE), [(0.12, 0.05, 1.26), (0.5, 0.2, 1.7), (0.55, 0.3, 2.15), (0, 0.35, 2.3)], 0.06)


@scene
def look():
    """A palette and a brush."""
    wood = paint(WHITE)
    parts = [ball(wood, (0, 0, 0), (1.25, 0.16, 1.05)), ball(wood, (0.5, 0, -0.2), (0.95, 0.16, 0.8))]
    melt(wood, parts, soft=6)
    ball(paint("#aebcdc"), (0.62, -0.13, -0.5), (0.2, 0.06, 0.17))
    for x, z, tint in ((-0.78, 0.12, BLUE), (-0.45, 0.6, VIOLET), (0.1, 0.72, PINK), (0.65, 0.42, ORANGE), (-0.55, -0.42, "#6fd18b")):
        ball(paint(tint, rough=0.2, coat=1), (x, -0.16, z), (0.24, 0.13, 0.22))
    tube(paint(ORANGE), [(-0.05, -0.55, -0.1), (0.6, -0.6, 0.62), (1.3, -0.62, 1.4)], 0.09, 0.7)
    tube(paint("#c4ccdb", metal=1.0, rough=0.25), [(-0.06, -0.55, -0.11), (-0.24, -0.53, -0.31)], 0.11)
    cone(paint(BLUE), (-0.41, -0.51, -0.5), 0.02, 0.13, 0.46, (0, 42, 0), round_=0.02)


@scene
def protection():
    """The shield of Security, with a battlement."""

    def shield(material, scale, y, thick):
        outline = [(0, 1.18), (0.45, 1.0), (1.0, 0.92), (1.02, 0.1), (0.8, -0.55), (0.42, -1.0), (0, -1.25)]
        outline += [(-x, z) for x, z in reversed(outline[1:-1])]
        curve = bpy.data.curves.new("shield", "CURVE")
        curve.dimensions, curve.fill_mode, curve.extrude = "2D", "BOTH", thick
        curve.bevel_depth, curve.bevel_resolution, curve.resolution_u = 0.09, 8, 24
        line = curve.splines.new("BEZIER")
        line.bezier_points.add(len(outline) - 1)
        for point, (x, z) in zip(line.bezier_points, outline):
            point.co = (x * scale, z * scale, 0)
            point.handle_left_type = point.handle_right_type = "AUTO"
        line.use_cyclic_u = True
        item = bpy.data.objects.new("shield", curve)
        item.location, item.rotation_euler = (0, y, 0), (math.pi / 2, 0, 0)
        bpy.context.scene.collection.objects.link(item)
        curve.materials.append(material)

    shield(paint(WHITE), 1.16, 0.1, 0.12)
    shield(paint(BLUE, rough=0.25, coat=0.9), 0.97, -0.12, 0.1)
    white = paint(WHITE)
    box(white, (0, -0.4, -0.22), (0.86, 0.2, 0.62), round_=0.06)
    for x in (-0.33, 0, 0.33):
        box(white, (x, -0.4, 0.2), (0.2, 0.2, 0.36), round_=0.05)
    box(paint(BLUE), (0, -0.5, -0.34), (0.2, 0.06, 0.38), round_=0.09)


@scene
def ready():
    """The blackbird, in its castle."""
    blackbird()
    stone = paint(WHITE, rough=0.6)
    for i in range(-1, 2):
        box(stone, (i * 1.02, -1.35, -1.3), (0.66, 0.6, 0.66), round_=0.12)
    box(stone, (0, -1.35, -1.75), (2.98, 0.7, 0.56), round_=0.14)
    # What would be seen of the body under the wall.
    box(stone, (0, 0.2, -2.6), (2.6, 2.4, 1.4), round_=0.3)


__all__ = ["SCENES", "eyes"]
