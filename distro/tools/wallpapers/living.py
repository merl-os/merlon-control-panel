"""The M of DNA with everything on the board moving: build() makes it once, and what it returns puts it at any moment.

Every movement comes back to where it began after a loop, so that the film has no end. What goes up and down
is as long below the floor as it needs: only its place changes, never its shape.
"""

import math

import bpy
from mathutils import Matrix, Vector
from shapely.geometry import Polygon, box

import collage
from collage import FLOOR, Pieces, around, blunt, disc, placed

LOOP = 24  # seconds
SPINS = 2  # turns of the helix in a loop
DEEP = 1.8  # how much of what goes up and down is below the floor, at least


def wave(t, times, phase=0.0, low=-1.0, high=1.0):
    """From low to high and back, that many times in a loop."""
    return low + (high - low) * (0.5 - 0.5 * math.cos(2 * math.pi * (times * t + phase)))


class Living(Pieces):
    """The pieces, that also remember how each one moves: moves has functions of the moment, from 0 to 1."""

    def __init__(self, dark, palette):
        super().__init__(dark, palette)
        self.moves, self.groups = [], {}

    def take(self, group, make, *arguments, **options):
        """What make adds to the scene, under one handle that is at the origin."""
        before = set(bpy.data.objects)
        make(*arguments, **options)
        handle = bpy.data.objects.new(group, None)
        collage.link(handle)
        for item in set(bpy.data.objects) - before - {handle}:
            item.parent = handle
            self.groups[item.name] = group
        return handle

    def move(self, handle, place):
        """place(t) is (x, y, z), or (x, y, z, turn), with the turn in degrees."""

        def apply(t):
            x, y, z, *turn = place(t)
            handle.location = (x, y, z)
            if turn:
                handle.rotation_euler = (0, 0, math.radians(turn[0]))

        self.moves.append(apply)
        return handle

    def column(self, group, shape, height, tone, rounded=0.05):
        """A piece that goes up and down: height(t) is how much of it is above the floor."""
        handle = self.take(group, self.flat, shape, -DEEP, 0, tone, rounded)
        return self.move(handle, lambda t: (0, 0, FLOOR + height(t)))


def build(dark):
    collage.reset()
    put, z = Living(dark, "blue"), FLOOR
    turn = lambda start, turns: lambda t: math.radians(start) + 2 * math.pi * turns * t  # noqa: E731

    def orbit(group, make, middle, radius, start, turns, height):
        """Something made at the origin that goes round a place."""
        angle = turn(start, turns)
        x, y = middle
        return put.move(
            put.take(group, make), lambda t: (x + radius * math.cos(angle(t)), y + radius * math.sin(angle(t)), z + height(t))
        )

    def dots(group, middle, radius, count, size, tone, steps, height):
        """A circle of equal balls: a few places forward are enough to come back to the beginning."""
        handle = put.take(group, put.balls, around(0, 0, 0, radius, count), size, tone)
        put.move(handle, lambda t: (*middle, z + height(t), 360 * steps / count * t))

    # The cell, in the notch: three orbits that never cross, between the nucleus and the wall.
    cell = Vector((0, 4.3))
    core = cell + Vector((0.14, 0.08))
    rise = lambda t: wave(t, 1, 0.1, -0.03, 0.05)  # noqa: E731
    put.column("cell", disc(*cell, 2.9).difference(disc(*cell, 2.38)), lambda t: 0.25 + rise(t), 0.4)
    put.column("cell", disc(*cell, 1.95), lambda t: 0.35 + rise(t), 0.45)
    put.column("cell wall", disc(*cell, 2.35).difference(disc(*cell, 2.0)), lambda t: wave(t, 2, 0.3, 0.55, 0.80), 0.55)
    dots("cell", cell, 2.62, 48, 0.065, 0.7, 8, lambda t: 0.28 + rise(t))
    put.move(put.take("nucleus", put.ball, 0, 0, 0, 0.56, "a"), lambda t: (*core, z + 1.03 + wave(t, 2, 0, -0.05, 0.05)))
    gyre = put.take("ring of the nucleus", put.ring, 0, 0, 0, 0.81, 0.055, "e")

    def tilt(t):
        lean = Matrix.Rotation(math.radians(13), 4, "X")
        spin = Matrix.Rotation(2 * math.pi * 2 * t, 4, "Z")
        gyre.matrix_world = Matrix.Translation((*core, z + 1.03)) @ spin @ lean @ spin.inverted()

    put.moves.append(tilt)
    for far, turns, balls in (
        (0.15, 1, ((0, 0.075, "e"), (58, 0.06, "g"), (131, 0.075, "e"), (212, 0.075, 0.2), (290, 0.075, "e"))),
        (0.46, -1, ((10, 0.11, "g"), (47, 0.11, "b"), (110, 0.10, "g"), (171, 0.12, 0.2), (203, 0.10, "g"), (262, 0.12, "b"), (318, 0.10, 0.2))),
        (0.81, 0.5, tuple((side + a, size, tone) for side in (0, 180) for a, size, tone in ((0, 0.12, "b"), (29, 0.09, "e"), (84, 0.11, 0.2), (126, 0.12, "b")))),
    ):  # fmt: skip
        middle, radius = core.lerp(cell, far), 1.0 + far * 0.97
        for i, (start, size, tone) in enumerate(balls):
            float_ = lambda t, size=size, start=start, far=far: 0.35 + rise(t) + size + 0.02 + wave(t, 2, (start % 180) / 97 + far, 0, 0.08)  # noqa: E731
            orbit(f"orbit {far} {i}", lambda size=size, tone=tone: put.ball(0, 0, 0, size, tone), middle, radius, start, turns, float_)

    # The plate of wells: pegs that come out and go in, one after another along the strokes of the M.
    plate = 0, -3.7, 3.9, 2.3, 9, 5
    put.take("plate", put.board, *plate, 0.145, z, z + 0.5, 0.62)
    wells = put.holes(*plate)
    strokes = [((2, j), "b") for j in range(5)] + [((3, 3), "b"), ((4, 2), "e"), ((5, 3), "a")] + [((6, j), "a") for j in range(4, -1, -1)]
    for i, (well, tone) in enumerate(strokes):
        put.column(f"peg {i}", disc(*wells[well], 0.122), lambda t, i=i: wave(t, 2, -i / len(strokes), 0.12, 1.7), tone, 0.045)

    # On the left: a ball that goes round inside its ring.
    left = Vector((-8.7, 3.6))
    put.column("left disc", disc(*left, 2.0).difference(disc(*left, 1.43)).union(disc(*left, 0.77)), lambda t: wave(t, 1, 0.5, 0.21, 0.29), 0.1)
    put.column("left ring", disc(*left, 1.4).difference(disc(*left, 0.8)), lambda t: wave(t, 2, 0.6, 0.42, 0.72), 0.3)
    dots("left disc", left, 1.7, 36, 0.055, "e", -6, lambda t: wave(t, 1, 0.5, 0.21, 0.29) + 0.02)
    orbit("left ball", lambda: put.ball(0, 0, 0, 0.5, "b"), left, 0.22, 60, 2, lambda t: 0.82)

    side = 0.42
    cells = (0, 0, 0.3, 0), (1, 0, "b", 0.45), (0, 1, 0.45, 0.7), (1, -1, "e", 0.15), (0, -1, 0.35, 0.33), (2, 0, 0.2, 0.85)
    for i, j, tone, phase in cells:
        middle = (-8.6 + i * 1.5 * side, -0.35 + (j + (i % 2) / 2) * side * 3**0.5, 0)
        shape = Polygon([corner[:2] for corner in around(*middle, side - 0.03, 6)]).buffer(-0.05).buffer(0.05, quad_segs=6)
        put.column(f"hexagon {i} {j}", shape, lambda t, phase=phase: wave(t, 2, phase, 0.22, 1.0), tone, 0.04)

    rings = (1.5, 0.35), (1.15, "e"), (0.8, "c"), (0.45, "a")
    for i, (radius, tone) in enumerate(rings):
        shape = disc(0, 0, radius).intersection(box(-20, 0, 20, 20))
        if i + 1 < len(rings):
            shape = shape.difference(disc(0, 0, rings[i + 1][0] + 0.03))
        half = put.take(f"rainbow {i}", put.flat, blunt(shape), 0, 0.17 * (i + 1), tone)
        put.move(half, lambda t, i=i: (-8.5, -4.55, z, wave(t, 2, i * 0.18, -20, 20)))

    for i in range(6):
        size = 1.3 / 6
        start = -2.9 - 0.65 + i * size
        shape = box(start + 0.015, -2.25, start + size - 0.015, -0.75)
        put.column(f"bar {i}", shape, lambda t, i=i: wave(t, 3, -i / 6, 0.10, 0.80), 0.4, size * 0.3)
    knob = -2.45, -2.0
    hover = lambda t: wave(t, 2, 0.2, 0.88, 0.98)  # noqa: E731
    put.move(put.take("knob", put.disc, 0, 0, 0.45, 0, 0.35, "d"), lambda t: (*knob, z + hover(t)))
    orbit("top of the knob", lambda: put.disc(0, 0, 0.2, 0, 0.25, "e"), knob, 0.17, 0, -2, lambda t: hover(t) + 0.355)
    for i, (length, tone, phase) in enumerate(((0.9, "g", 0), (1.3, "c", 0.5))):
        pill = put.take(f"capsule {i}", put.capsule, 0, 0, 0, length, 0.14, tone)
        put.move(pill, lambda t, i=i, phase=phase: (-3.2 + wave(t, 2, phase, -0.3, 0.3), -3.5 - 0.36 * i, z + 0.17))

    # On the right.
    put.move(put.take("benzene", lambda: benzene(put, 0.62, 0.2)), lambda t: (8.0, 2.7, z + wave(t, 2, 0, 0.42, 0.6), 360 * t))
    right = Vector((8.3, -1.0))
    lift = lambda t: wave(t, 2, 0.8, 0.28, 0.46)  # noqa: E731
    put.column("right ring", disc(*right, 1.25).difference(disc(*right, 0.8)), lift, 0.85)
    dots("right ring", right, 1.02, 24, 0.05, "e", 6, lambda t: lift(t) + 0.02)
    orbit("right ball", lambda: put.ball(0, 0, 0, 0.55, "f"), right, 0.18, 200, -2, lambda t: 0.57)
    count, tones = 5, (0.8, 0.9)
    climb = lambda t, i: wave(t, 2, -i / count, 0.18, 0.9)  # noqa: E731
    for i in range(count):
        start = -0.95 + 1.9 * i / count
        shape = placed(box(start, -0.6, start + 1.9 / count - 0.012, 0.6), 8.5, -4.2, -20)
        put.column(f"step {i}", shape, lambda t, i=i: climb(t, i), tones[i % 2], 0.03)
    top = placed(box(0.57, -0.1, 0.938, 0.1), 8.5, -4.2, -20).centroid
    put.move(put.take("ball of the steps", put.ball, 0, 0, 0, 0.17, "a"), lambda t: (top.x, top.y, z + climb(t, 4) + 0.18))
    atoms = [(0, 0, 0.12, 0.34, "b"), (-0.6, -0.5, 0, 0.2, "e"), (0.6, -0.45, 0, 0.2, "e")]
    water = put.take("water", put.molecule, atoms, [(0, 1), (0, 2)], 0.06)
    put.move(water, lambda t: (3.0, -1.6, z + wave(t, 2, 0.4, 0.3, 0.5), -360 * t))

    # The smallest: pairs that go round each other, and crosses that turn like wheels.
    for i, (x, y, turns) in enumerate(((-3.4, -4.7, 1), (3.35, -4.45, -1), (7.15, 0.3, 2), (-9.45, -2.35, -1), (-6.3, 4.35, 1))):
        orbit(f"pair {i} a", lambda: put.ball(0, 0, 0, 0.12, "a"), (x, y), 0.16, 40 * i, turns, lambda t: 0.13)
        orbit(f"pair {i} b", lambda: put.ball(0, 0, 0, 0.085, "e"), (x, y), 0.22, 40 * i + 180, turns, lambda t: 0.095)
    crosses = (-6.6, 5.1, 0.17, "a", 0.5), (-7.6, -2.6, 0.18, "b", -0.5), (6.9, 4.6, 0.17, "b", 0.5), (3.3, -3.1, 0.17, "a", -0.75), (6.9, -2.9, 0.16, "e", 0.5), (-6.6, 2.0, 0.15, "e", -0.5)  # fmt: skip
    for i, (x, y, size, tone, turns) in enumerate(crosses):
        wheel = put.take(f"cross {i}", put.cross, 0, 0, size, 0, 0.22, tone, 0)
        put.move(wheel, lambda t, x=x, y=y, turns=turns: (x, y, z + 0.01, 20 + 360 * turns * t))
    orbit("moon of a cross", lambda: put.ball(0, 0, 0, 0.085, "e"), (6.9, 4.6), 0.4, 320, -1, lambda t: 0.095)
    orbit("alone 0", lambda: put.ball(0, 0, 0, 0.12, "a"), (9.75, 0.4), 0.13, 0, 1, lambda t: 0.13)
    orbit("alone 1", lambda: put.ball(0, 0, 0, 0.085, "e"), (-1.5, -1.5), 0.15, 0, -2, lambda t: 0.095)

    # The wire, that waves.
    places = (-11, 1.55), (-8, 1.0), (-5, 1.5), (-2.6, 0.4), (0, 0.6), (3, 0.4), (5.5, 1.0), (8, 0.85), (11, 1.4)
    put.take("wire", put.wire, [(x, y, z + 0.3) for x, y in places], 0.042, "e")
    points = next(item for item in bpy.data.objects if put.groups.get(item.name) == "wire").data.splines[0].points

    def swing(t):
        for i, (point, (x, y)) in enumerate(zip(points, places)):
            point.co = (x, y + wave(t, 2, -i * 0.21, -0.09, 0.09), z + 0.3 + wave(t, 2, -i * 0.21 + 0.25, -0.08, 0.12), 1)

    put.moves.append(swing)

    corners = [(-5.7, -8.5), (-5.0, 5.3), (0, -2.1), (5.0, 5.3), (5.7, -8.5)]
    line, strands = collage.rounded_line(corners, (1.5, 1.2, 1.5), 0.02), []

    def spin(t):
        """The helix is made again at every moment: turning it is another shape, because its line is not straight."""
        for item in strands:
            data = item.data
            bpy.data.objects.remove(item)
            bpy.data.meshes.remove(data)
        before = set(bpy.data.objects), set(bpy.data.materials)
        collage.helix(dark, line, 0.02, 1.1, 0.98, 3.7, 0.86, 40 + 360 * SPINS * t, 0.13)
        strands[:] = [item for item in bpy.data.objects if item not in before[0]]
        for item in strands:
            put.groups[item.name] = "helix"
        for old in [m for m in before[1] if not m.users]:
            bpy.data.materials.remove(old)

    put.moves.append(spin)
    look = collage.develop(dark)

    def at(t):
        for apply in put.moves:
            apply(t)
        bpy.context.view_layer.update()

    return at, look, put.groups


def benzene(put, side, radius):
    """That of the pieces, at the origin: a ring of six, with another three around."""
    ring = around(0, 0, 0.13, side, 6, 30, 390)
    rest = [around(0, 0, 0, side * 1.78, 6, 30, 390)[i] for i in (1, 3, 5)]
    atoms = [(*place, radius, "c") for place in ring] + [(*place, radius * 0.7, tone) for place, tone in zip(rest, "abg")]
    put.molecule(atoms, [(i, (i + 1) % 6) for i in range(6)] + [(1, 6), (3, 7), (5, 8)], radius / 4)
