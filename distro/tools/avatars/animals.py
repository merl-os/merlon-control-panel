"""The characters. Each function builds one in front of the camera of toys.py, and says in its decorator the two colours
of its background, from the top left to the bottom right."""

from toys import *

AVATARS = {}


def avatar(name, first, last, **view):
    def keep(build):
        AVATARS[name] = (build, first, last, view)
        return build

    return keep


INK = "#15161c"


def eyes(x=0.36, z=0.1, y=-0.9, size=0.13, tall=1.25, iris=None, shine=True):
    for side in (-1, 1):
        if iris:
            ball(paint(iris, rough=0.2, coat=1), (side * x, y + 0.02, z), (size * 1.32, size * 0.6, size * 1.32))
            ball(paint(INK, rough=0.08, coat=1), (side * x, y - size * 0.38, z), (size * 0.85, size * 0.4, size * 0.95))
        else:
            ball(paint(INK, rough=0.08, coat=1), (side * x, y, z), (size, size * 0.7, size * tall))
        if shine:
            glint = paint("#ffffff", glow=1.5)
            ball(glint, (side * x + size * 0.32, y - size * 0.72, z + size * 0.45), size * 0.25)


def blush(value, x=0.58, z=-0.2, y=-0.76):
    for side in (-1, 1):
        ball(paint(value, rough=0.8, coat=0), (side * x, y, z), (0.15, 0.05, 0.09), (0, 0, side * 32))


def smile(z=-0.36, y=-0.93, wide=0.13, value=INK, thick=0.022):
    """The two curves under a nose."""
    for side in (-1, 1):
        points = [(0, y, z), (side * wide * 0.25, y, z - wide * 0.55), (side * wide * 0.8, y + 0.01, z - wide * 0.55), (side * wide * 1.15, y + 0.03, z - wide * 0.05)]
        tube(value, points, thick)


def body(value, belly=None, wide=0.95, z=-1.75):
    ball(value, (0, 0.15, z), (wide, 0.75, 1.0))
    if belly:
        ball(belly, (0, -0.12, z - 0.02), (wide * 0.68, 0.58, 0.86))


@avatar("blackbird", "#ffd36b", "#ff8a3d", at=(-3.2, -8.4, 0.9))
def blackbird():
    coat, beak = paint("#1f2536", rough=0.35, coat=0.5), paint("#ffa51f", rough=0.3)
    melt(coat, [ball(coat, (0, 0, 0), (0.98, 0.98, 0.95)), ball(coat, (0, 0.3, -1.6), (1.12, 1.1, 1.2))])
    cone(beak, (0, -1.22, -0.08), 0.27, 0.03, 0.75, (90, 0, 0), flat=0.72, round_=0.03)
    for side in (-1, 1):
        ring(beak, (side * 0.46, -0.82, 0.2), 0.17, 0.045, (90, 0, side * 30))
        ball(paint(INK, rough=0.05, coat=1), (side * 0.46, -0.83, 0.2), (0.155, 0.1, 0.155), (0, 0, side * 30))
        ball(paint("#ffffff", glow=1.5), (side * 0.46 + 0.05, -0.95, 0.27), 0.04)
        ball(paint("#2c3550", rough=0.35, coat=0.5), (side * 1.02, 0.35, -1.6), (0.28, 0.8, 0.85), (15, 0, 0))
    # A tuft combed backwards.
    for side, tall in ((-0.13, 0.26), (0.13, 0.26), (0, 0.36)):
        ball(coat, (side, 0.2, 0.98), (0.09, 0.13, tall), (-38, side * 130, 0))


@avatar("fox", "#7ee0c3", "#1f9e8f")
def fox():
    fur, cream = paint("#f47b2a"), paint("#fff3e2")
    for side in (-1, 1):
        cone(fur, (side * 0.62, 0.05, 0.92), 0.4, 0.05, 0.85, (0, side * 20, 0), flat=0.5, round_=0.06)
        cone(paint("#3b2a2a"), (side * 0.62, -0.14, 0.88), 0.24, 0.03, 0.56, (0, side * 20, 0), flat=0.3, round_=0.03)
        ball(cream, (side * 0.47, -0.42, -0.28), (0.52, 0.52, 0.42), (0, side * -14, side * 12))
    ball(fur, size=(1.08, 0.92, 0.88))
    ball(cream, (0, -0.86, -0.3), (0.3, 0.4, 0.22))
    ball(paint(INK, rough=0.15, coat=1), (0, -1.24, -0.2), (0.12, 0.09, 0.09))
    smile(-0.34, -1.2, 0.11)
    eyes(0.4, 0.1, -0.84, 0.115)
    body(fur, cream)


@avatar("cat", "#c9b6ff", "#7a5cf0")
def cat():
    fur, light_ = paint("#5b6475"), paint("#f2f4f8")
    for side in (-1, 1):
        cone(fur, (side * 0.6, 0.05, 0.86), 0.42, 0.06, 0.72, (0, side * 22, 0), flat=0.5, round_=0.07)
        cone(paint("#ff9fb0"), (side * 0.6, -0.15, 0.83), 0.26, 0.04, 0.46, (0, side * 22, 0), flat=0.3, round_=0.04)
        for turn in (-7, 7):
            z = -0.24 + turn / 90
            tube(light_, [(side * 0.5, -0.88, z), (side * 0.9, -0.95, z + turn / 160), (side * 1.25, -0.88, z + turn / 60)], 0.012, 0.4)
    ball(fur, size=(1.06, 0.93, 0.9))
    for side in (-1, 1):
        ball(light_, (side * 0.15, -0.87, -0.29), (0.2, 0.16, 0.16))
    ball(light_, (0, -0.83, -0.42), (0.16, 0.14, 0.13))
    ball(paint("#ff8fa3", rough=0.2), (0, -1.02, -0.17), (0.085, 0.06, 0.06))
    eyes(0.4, 0.13, -0.8, 0.17, iris="#ffd84d")
    for x in (-0.2, 0, 0.2):
        ball(paint("#3d4452"), (x, -0.55, 0.72 - abs(x) * 0.3), (0.055, 0.06, 0.2), (42, 0, 0))
    body(fur, light_)


@avatar("owl", "#8ec5ff", "#2f62d9")
def owl():
    dark, face, beak = paint("#8a5a3c"), paint("#f7e3c4"), paint("#ffae2b", rough=0.3)
    melt(dark, [ball(dark, size=(1.08, 0.95, 0.95)), ball(dark, (0, 0.1, -1.5), (1.14, 0.95, 1.15))]
         + both(lambda side: cone(dark, (side * 0.72, 0, 0.78), 0.3, 0.05, 0.7, (0, side * 34, 0), flat=0.6, round_=0.03)))
    for side in (-1, 1):
        ball(face, (side * 0.4, -0.6, 0.06), (0.47, 0.38, 0.48), (0, 0, side * 16))
        ball(paint("#ffcf40", rough=0.15, coat=1), (side * 0.38, -0.9, 0.08), (0.29, 0.14, 0.29), (0, 0, side * 10))
        ball(paint(INK, rough=0.05, coat=1), (side * 0.37, -0.99, 0.08), (0.19, 0.1, 0.19), (0, 0, side * 10))
        ball(paint("#ffffff", glow=1.5), (side * 0.37 + 0.07, -1.09, 0.16), 0.05)
        ball(paint("#75492f"), (side * 1.02, -0.05, -1.55), (0.26, 0.62, 0.85), (0, side * -8, 0))
    cone(beak, (0, -1.02, -0.2), 0.13, 0.02, 0.34, (150, 0, 0), flat=0.8, round_=0.02)
    ball(face, (0, -0.35, -1.65), (0.8, 0.6, 0.9))
    for row, count in ((-1.12, 3), (-1.36, 4)):
        for i in range(count):
            x = (i - (count - 1) / 2) * 0.27
            ball(dark, (x, -0.86 + abs(x) * 0.18, row), (0.075, 0.05, 0.06))


@avatar("panda", "#b8f08a", "#3fae5a")
def panda():
    white, black = paint("#f8f8f6"), paint("#23252d")
    for side in (-1, 1):
        ball(black, (side * 0.74, 0.1, 0.72), (0.35, 0.25, 0.35))
        ball(black, (side * 0.4, -0.76, 0.04), (0.25, 0.16, 0.31), (0, side * 28, side * 20))
        ball(paint("#ffffff", rough=0.1, coat=1), (side * 0.37, -0.9, 0.08), (0.105, 0.06, 0.115))
        ball(paint(INK, rough=0.05, coat=1), (side * 0.36, -0.95, 0.08), (0.075, 0.04, 0.085))
    ball(white, size=(1.1, 0.94, 0.94))
    ball(white, (0, -0.82, -0.28), (0.32, 0.22, 0.23))
    ball(paint(INK, rough=0.15, coat=1), (0, -1.05, -0.18), (0.12, 0.07, 0.08))
    smile(-0.26, -1.04, 0.11)
    blush("#ffb3bf", 0.68, -0.3, -0.7)
    body(black, None, 1.0)


@avatar("bear", "#ffb3a1", "#e8506a")
def bear():
    fur, light_ = paint("#a86b42"), paint("#ecc79c")
    for side in (-1, 1):
        ball(fur, (side * 0.76, 0.08, 0.7), (0.35, 0.25, 0.35))
        ball(light_, (side * 0.76, -0.1, 0.7), (0.2, 0.14, 0.2))
    ball(fur, size=(1.07, 0.94, 0.94))
    ball(light_, (0, -0.8, -0.26), (0.4, 0.3, 0.3))
    ball(paint(INK, rough=0.15, coat=1), (0, -1.1, -0.12), (0.14, 0.08, 0.1))
    smile(-0.24, -1.1, 0.12)
    eyes(0.38, 0.13, -0.86, 0.105)
    body(fur, light_)


@avatar("penguin", "#a5ecff", "#2aa5dc")
def penguin():
    coat, white, beak = paint("#27324a", rough=0.35, coat=0.5), paint("#fbfcff"), paint("#ffa51f", rough=0.3)
    melt(coat, [ball(coat, size=(1.0, 0.92, 0.94)), ball(coat, (0, 0.12, -1.5), (1.15, 0.95, 1.2))])
    for side in (-1, 1):
        ball(white, (side * 0.32, -0.5, -0.04), (0.43, 0.46, 0.48), (0, side * -8, side * 10))
        ball(coat, (side * 1.12, -0.05, -1.5), (0.18, 0.45, 0.85), (0, side * -16, 0))
    ball(white, (0, -0.5, -0.32), (0.6, 0.42, 0.38))
    ball(white, (0, -0.28, -1.6), (0.85, 0.68, 0.98))
    ball(beak, (0, -1.0, -0.13), (0.2, 0.24, 0.1))
    eyes(0.34, 0.1, -0.92, 0.1)
    blush("#ffb0a0", 0.52, -0.2, -0.83)
    ring(paint("#ef4b5f", rough=0.7, coat=0), (0, 0.02, -0.86), 0.76, 0.2, (0, 0, 0), (1.03, 0.98, 0.9))
    box(paint("#ef4b5f", rough=0.7, coat=0), (0.46, -0.86, -1.3), (0.34, 0.16, 0.8), (6, 8, 0), 0.07)


@avatar("frog", "#ffe27a", "#f0a51e")
def frog():
    skin, belly = paint("#58b947", rough=0.3, coat=0.6), paint("#e3f3b4")
    parts = [ball(skin, (0, 0, -0.1), (1.12, 0.92, 0.8))] + both(lambda side: ball(skin, (side * 0.56, -0.12, 0.6), 0.37))
    melt(skin, parts, soft=8)
    for side in (-1, 1):
        ball(paint("#fffef2", rough=0.1, coat=1), (side * 0.57, -0.32, 0.64), (0.27, 0.24, 0.27))
        ball(paint(INK, rough=0.05, coat=1), (side * 0.55, -0.51, 0.64), (0.16, 0.09, 0.18))
        ball(paint("#ffffff", glow=1.5), (side * 0.55 + 0.06, -0.6, 0.72), 0.045)
        ball(paint("#3f8f35"), (side * 0.09, -0.99, 0.0), (0.03, 0.02, 0.022))
    tube(paint("#2f6b2a"), [(-0.62, -0.77, -0.16), (-0.4, -0.92, -0.38), (0, -0.98, -0.45), (0.4, -0.92, -0.38), (0.62, -0.77, -0.16)], 0.028)
    blush("#ff9d7a", 0.76, -0.24, -0.66)
    body(skin, belly, 0.92, -1.7)


@avatar("rabbit", "#ffc4e1", "#e35fae", at=(0, -9, 0.75), target=(0, 0, 0.3), view=3.9)
def rabbit():
    fur, pink = paint("#fbf6f1"), paint("#ffb3c4")
    for side, turn in ((-1, 10), (1, 24)):
        ball(fur, (side * 0.42, 0.12, 1.12), (0.24, 0.17, 0.72), (0, turn * side, 0))
        ball(pink, (side * 0.425, -0.01, 1.1), (0.135, 0.09, 0.54), (0, turn * side, 0))
    ball(fur, size=(1.0, 0.92, 0.88))
    for side in (-1, 1):
        ball(fur, (side * 0.14, -0.85, -0.28), (0.2, 0.16, 0.16))
    box(paint("#ffffff", rough=0.2), (0, -0.93, -0.47), (0.15, 0.05, 0.17), round_=0.03)
    ball(paint("#ff7d98", rough=0.2), (0, -1.0, -0.16), (0.085, 0.06, 0.06))
    eyes(0.38, 0.08, -0.84, 0.115)
    blush("#ffc0cc", 0.6, -0.2, -0.72)
    body(fur, None, 0.88)


@avatar("koala", "#9af0e6", "#4a7fe0")
def koala():
    fur, light_ = paint("#98a2b3", rough=0.6), paint("#eef1f6", rough=0.7)
    for side in (-1, 1):
        ball(fur, (side * 0.98, 0.08, 0.42), (0.5, 0.26, 0.48))
        ball(light_, (side * 1.0, -0.12, 0.4), (0.32, 0.16, 0.3))
    ball(fur, size=(1.0, 0.92, 0.92))
    ball(paint("#2b2e38", rough=0.25, coat=0.8), (0, -0.96, -0.1), (0.2, 0.16, 0.31))
    smile(-0.44, -0.86, 0.13)
    eyes(0.42, 0.12, -0.83, 0.105)
    blush("#ffb0b8", 0.56, -0.24, -0.76)
    body(fur, light_, 0.92)


@avatar("tiger", "#8fa8ff", "#4a3fd0")
def tiger():
    fur, white, line = paint("#ffa02e"), paint("#fff6ea"), paint("#2c2522")
    for side in (-1, 1):
        ball(fur, (side * 0.72, 0.08, 0.7), (0.34, 0.24, 0.34))
        ball(white, (side * 0.72, -0.1, 0.7), (0.19, 0.13, 0.19))
        ball(white, (side * 0.17, -0.82, -0.3), (0.25, 0.2, 0.2))
        ball(white, (side * 0.4, -0.72, 0.32), (0.19, 0.12, 0.1), (0, side * 12, side * 18))
        for z, long in ((0.1, 0.3), (-0.12, 0.34), (-0.34, 0.26)):
            tube(line, [(side * 1.045, -0.2, z), (side * 0.96, -0.5, z - 0.02), (side * (1.02 - long), -0.72, z - 0.05)], 0.055, 0.2)
    ball(fur, size=(1.07, 0.93, 0.92))
    for x, long in ((-0.24, 0.2), (0, 0.32), (0.24, 0.2)):
        tube(line, [(x * 1.1, -0.42, 0.84), (x, -0.62, 0.72), (x * 0.8, -0.8, 0.84 - long - 0.12)], 0.055, 0.25)
    ball(paint("#ff7d8c", rough=0.2), (0, -1.04, -0.16), (0.12, 0.07, 0.075))
    smile(-0.24, -1.02, 0.12)
    eyes(0.4, 0.1, -0.85, 0.115)
    body(fur, white)


@avatar("octopus", "#ffd0a8", "#ff6f61")
def octopus():
    skin = paint("#8f5be8", rough=0.3, coat=0.6)
    parts = [ball(skin, (0, 0, 0.25), (1.0, 0.92, 1.0)), ball(skin, (0, 0, -0.45), (0.8, 0.75, 0.5))]
    for angle in range(0, 360, 45):
        x, y = math.sin(math.radians(angle + 22)), -math.cos(math.radians(angle + 22))
        parts.append(tube(skin, [(x * 0.4, y * 0.4, -0.55), (x * 0.85, y * 0.8, -0.95), (x * 1.2, y * 1.1, -1.2), (x * 1.5, y * 1.3, -0.98)], 0.27, 0.5))
    bpy.ops.object.select_all(action="DESELECT")
    melt(skin, [item for item in bpy.context.scene.objects if item.type in ("MESH", "CURVE")], soft=8)
    eyes(0.36, 0.12, -0.86, 0.16)
    blush("#ff8fc0", 0.6, -0.14, -0.72)
    tube(INK, [(-0.12, -0.9, -0.16), (0, -0.92, -0.25), (0.12, -0.9, -0.16)], 0.025)
    for x, z, size in ((-0.42, 0.86, 0.13), (-0.12, 1.04, 0.09), (-0.6, 0.62, 0.07)):
        y = -0.92 * math.sqrt(max(0, 1 - x * x - (z - 0.25) ** 2))
        ball(paint("#b48cf5"), (x, y * 0.98, z), (size, 0.05, size))


@avatar("robot", "#c3ccd9", "#5f7391")
def robot():
    shell, dark, glow = paint("#f4f6fb", rough=0.25, coat=0.8), paint("#10131f", rough=0.08, coat=1), paint("#35e0ff", glow=5)
    box(shell, (0, 0, 0), (2.0, 1.5, 1.5), round_=0.45)
    box(dark, (0, -0.66, 0), (1.62, 0.3, 1.08), round_=0.14)
    for side in (-1, 1):
        box(glow, (side * 0.36, -0.82, 0.1), (0.2, 0.03, 0.34), round_=0.09)
        cone(paint("#ff8b3d"), (side * 1.07, 0, 0), 0.33, 0.33, 0.24, (0, 90, 0), round_=0.07)
    tube(glow, [(-0.2, -0.82, -0.24), (-0.08, -0.82, -0.33), (0.08, -0.82, -0.33), (0.2, -0.82, -0.24)], 0.03)
    tube(paint("#aab4c5", metal=0.8, rough=0.3), [(0, 0, 0.7), (0, 0, 0.95), (0, 0, 1.12)], 0.05)
    ball(paint("#ff8b3d", glow=0.4), (0, 0, 1.22), 0.15)
    cone(paint("#aab4c5", metal=0.8, rough=0.3), (0, 0, -0.85), 0.4, 0.4, 0.3)
    box(shell, (0, 0.05, -1.8), (1.7, 1.2, 1.7), round_=0.4)
    ball(glow, (0.38, -0.56, -1.32), (0.08, 0.05, 0.08))


@avatar("astronaut", "#5a4fcf", "#141a4a")
def astronaut():
    suit, trim = paint("#f6f7fb", rough=0.5), paint("#ff7a3c")
    skin = paint("#e9b48c", soft=0.2)
    ball(suit, (0, 0.12, 0.05), (1.14, 1.08, 1.1))
    ring(paint("#c9cfdb", rough=0.3), (0, -0.62, 0.04), 0.84, 0.13, (90, 0, 0), (1.04, 0.94, 1))
    ball(paint("#0d1230", rough=0.04, coat=1), (0, -0.42, 0.04), (0.86, 0.62, 0.8))
    # What the visor reflects: a planet, its ring and some stars.
    ball(paint("#ff9b52", glow=0.5), (-0.24, -0.97, 0.12), (0.23, 0.06, 0.23), (0, 0, -14))
    ring(paint("#ffd9a8", glow=0.6), (-0.24, -1.03, 0.12), 0.34, 0.022, (70, 24, 0))
    for x, z, size in ((0.36, 0.38, 0.035), (0.5, 0.05, 0.025), (0.22, -0.3, 0.03), (-0.42, -0.36, 0.022), (0.12, 0.52, 0.02)):
        y = -0.42 - 0.62 * math.sqrt(1 - (x / 0.86) ** 2 - ((z - 0.04) / 0.8) ** 2)
        ball(paint("#ffffff", glow=4), (x, y, z), size)
    for side in (-1, 1):
        cone(trim, (side * 1.1, 0.12, 0.05), 0.3, 0.24, 0.26, (0, side * 90, 0), round_=0.06)
    ring(paint("#c9cfdb", rough=0.3), (0, 0.08, -0.98), 0.66, 0.15, (0, 0, 0))
    ball(suit, (0, 0.15, -2.0), (1.25, 0.9, 1.05))
    box(trim, (0, -0.72, -1.5), (0.5, 0.12, 0.22), (-14, 0, 0), 0.05)


@avatar("knight", "#ff9a8b", "#b3264a", at=(-3, -8.4, 0.9), target=(0, 0.1, 0.1), view=3.9)
def knight():
    steel, dark = paint("#c4ccdb", metal=1.0, rough=0.26, coat=0), paint("#12141d", rough=0.6)
    gold = paint("#ffc04d", metal=1.0, rough=0.25, coat=0)
    ball(steel, (0, 0.05, 0.1), (0.98, 1.0, 1.02))
    cone(steel, (0, 0.05, -0.45), 0.92, 0.98, 1.0, round_=0.05)
    ball(dark, (0, -0.1, 0.06), (0.93, 0.94, 0.2))
    visor = ball(steel, (0, -0.06, -0.38), (1.01, 1.06, 0.5))
    for side in (-1, 1):
        for i in range(3):
            x, z = side * (0.24 + i * 0.17), -0.42
            y = -0.06 - 1.06 * math.sqrt(1 - (x / 1.01) ** 2 - ((z + 0.38) / 0.5) ** 2)
            ball(dark, (x, y, z), (0.035, 0.05, 0.16), (0, 0, side * (14 + i * 12)))
        ball(gold, (side * 0.98, 0.0, -0.06), (0.1, 0.16, 0.16))
        ball(paint("#8fe3ff", glow=6), (side * 0.32, -0.93, 0.07), (0.1, 0.05, 0.075))
    tube(gold, [(0, -0.99, -0.75), (0, -1.12, -0.4), (0, -1.03, 0.12), (0, -0.88, 0.62), (0, -0.4, 1.06), (0, 0.3, 1.12)], 0.06)
    plume = paint("#ff4f6d", rough=0.6)
    melt(plume, [ball(plume, (0, y, z), (0.17, r, r)) for y, z, r in ((-0.1, 1.25, 0.28), (0.25, 1.38, 0.34), (0.65, 1.22, 0.34), (0.95, 0.85, 0.3), (1.1, 0.42, 0.24))])
    ring(steel, (0, 0.05, -0.98), 0.8, 0.13, (0, 0, 0))
    ball(steel, (0, 0.15, -2.0), (1.3, 0.9, 1.05))


@avatar("tower", "#8fd8ff", "#5a6cf0", at=(0, -9, 0.9), target=(0, 0, 0.1), view=4.1)
def tower():
    """The merlon that gives its name to the desktop."""
    stone, light_, dark = paint("#f1e4d3", rough=0.7, coat=0), paint("#fff8ee", rough=0.7, coat=0), paint("#d8c4ab", rough=0.8, coat=0)
    cone(stone, (0, 0, -0.85), 0.98, 0.86, 2.6, round_=0.05)
    cone(light_, (0, 0, 0.42), 1.08, 1.12, 0.4, round_=0.08)
    for i in range(6):
        angle = math.radians(i * 60 + 30)
        box(light_, (math.sin(angle) * 0.86, -math.cos(angle) * 0.86, 0.82), (0.5, 0.34, 0.56), (0, 0, i * 60 + 30), 0.08)
    for x, z in ((-0.55, -0.02), (0.6, -0.72), (-0.42, -1.12), (0.28, -1.3)):
        radius = 0.92 - (z + 0.85) * 0.046
        angle = math.asin(x / radius)
        box(dark, (x, -math.cos(angle) * radius, z), (0.32, 0.1, 0.16), (0, 0, math.degrees(angle)), 0.045)
    eyes(0.32, -0.32, -0.9, 0.11)
    blush("#ffb09a", 0.52, -0.54, -0.76)
    tube(INK, [(-0.12, -0.93, -0.52), (0, -0.95, -0.62), (0.12, -0.93, -0.52)], 0.025)
    tube(paint("#9a7350"), [(0, 0.2, 0.5), (0, 0.2, 1.1), (0, 0.2, 1.62)], 0.045)
    flag = paint("#ff5a5f", rough=0.6)
    box(flag, (0.33, 0.2, 1.42), (0.62, 0.05, 0.36), (0, 0, 8), 0.04)
