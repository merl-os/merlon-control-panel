#!/usr/bin/env -S uv run --script
# /// script
# requires-python = ">=3.13"
# dependencies = ["bpy==5.3.1", "pillow"]
# ///
"""Draws the avatars that the first boot assistant and the settings offer, or the drawings of the pages of the assistant.

    make.py avatars|art <folder> [--size 512] [--samples 96] [name…]

In the repository: `make.py avatars distro/setup/avatars` and `make.py art distro/setup/art --size 640`."""

import argparse
import sys
import tempfile
from pathlib import Path

sys.path.insert(0, str(Path(__file__).parent))

from PIL import Image, ImageChops  # noqa: E402

import animals  # noqa: E402
import scenes  # noqa: E402
import toys  # noqa: E402


def backdrop(first, last, size):
    """From the top left to the bottom right, with some light behind the head."""

    def rgb(value):
        return tuple(int(value[i : i + 2], 16) for i in (1, 3, 5))

    start, end, small = rgb(first), rgb(last), 128
    picture = Image.new("RGB", (small, small))
    for y in range(small):
        for x in range(small):
            t = (x * 0.35 + y * 0.65) / small
            shine = max(0, 1 - (((x / small - 0.5) ** 2 + (y / small - 0.42) ** 2) ** 0.5) / 0.55) * 0.22
            base = [a + (b - a) * t for a, b in zip(start, end)]
            picture.putpixel((x, y), tuple(round(c + (255 - c) * shine) for c in base))
    return picture.resize((size, size), Image.Resampling.BICUBIC)


def draw(name, out, size, samples):
    build, first, last, view = animals.AVATARS[name]
    toys.reset()
    build()
    toys.studio()
    with tempfile.TemporaryDirectory() as folder:
        file = Path(folder) / "character.png"
        toys.shoot(str(file), size, **{"target": (0, 0, -0.12), "view": 3.5, "samples": samples} | view)
        character = Image.open(file).convert("RGBA")
    picture = backdrop(first, last, size).convert("RGBA")
    picture.alpha_composite(character)
    picture.convert("RGB").save(out / f"{name.capitalize()}.png", optimize=True)


# Each one from the side that shows it best.
FROM = {
    "ready": {"at": (-2.6, -8.6, 0.9), "target": (0, -0.2, -0.35), "view": 4.1},
    "keyboard": {"at": (-2, -8.6, 1.5)},
    "region": {"at": (0, -9, 0.5)},
    "network": {"at": (-2, -8.6, 1)},
    "computer": {"at": (-2.6, -8.4, 1.6)},
    "look": {"at": (-1.8, -8.7, 0.8), "view": 4},
    "account": {"at": (-1.5, -8.8, 0.8), "target": (0, 0, 0.45), "view": 3.9},
}


def illustrate(name, out, size, samples):
    toys.reset()
    scenes.SCENES[name]()
    toys.studio()
    file = str(out / f"{name}.png")
    toys.shoot(file, size, **{"at": (-1.8, -8.7, 0.8), "view": 3.6, "samples": samples} | FROM.get(name, {}))
    if name == "ready":
        # The wall goes on below: it vanishes instead of being cut.
        picture = Image.open(file).convert("RGBA")
        fade = Image.linear_gradient("L").transpose(Image.Transpose.FLIP_TOP_BOTTOM).resize((size, size // 5))
        whole = Image.new("L", (size, size), 255)
        whole.paste(fade, (0, size - size // 5))
        picture.putalpha(ImageChops.multiply(picture.getchannel("A"), whole))
        picture.save(file, optimize=True)


def main():
    options = argparse.ArgumentParser(description=__doc__)
    options.add_argument("what", choices=["avatars", "art"])
    options.add_argument("folder", type=Path)
    options.add_argument("names", nargs="*")
    options.add_argument("--size", type=int, default=512)
    options.add_argument("--samples", type=int, default=96)
    options = options.parse_args()
    options.folder.mkdir(parents=True, exist_ok=True)
    make, all_ = (draw, animals.AVATARS) if options.what == "avatars" else (illustrate, scenes.SCENES)
    for name in options.names or all_:
        make(name, options.folder, options.size, options.samples)


if __name__ == "__main__":
    main()
