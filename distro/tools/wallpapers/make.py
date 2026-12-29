#!/usr/bin/env -S uv run --script
# /// script
# requires-python = "==3.13.*"
# dependencies = ["bpy==5.3.1", "pillow", "shapely"]
# ///
"""Draws the wallpapers of scenes.py and collage.py in distro/rootfs, with Blender on the processor.

    distro/tools/wallpapers/make.py [--draft] [scene[-logo]…]

Without names, all of them: about five minutes for each picture. Needs uv, that brings Blender from
PyPI; the dev container does not have it. With --draft, small and in build/wallpapers, to try a change.
"""

import json
import subprocess
import sys
import tempfile
from pathlib import Path

ROOT = Path(__file__).resolve().parents[3]
WALLPAPERS = ROOT / "distro" / "rootfs" / "usr" / "share" / "wallpapers"
# Scene -> folder, name and name in Spanish. PlasmaCenter is the one of a new account, whichever it is:
# the themes, the splash screen and those of lock and login look for that folder.
PACKAGES = {
    "ribbons": ("PlasmaCenter", "Ribbons", "Cintas"),
    "ribbons-logo": ("MerlonRibbonsLogo", "Ribbons, with the logo", "Cintas, con el logo"),
    "layers": ("MerlonLayers", "Layers", "Capas"),
    "layers-logo": ("MerlonLayersLogo", "Layers, with the logo", "Capas, con el logo"),
    "mosaic": ("MerlonMosaic", "Mosaic", "Mosaico"),
    "mosaic-logo": ("MerlonMosaicLogo", "Mosaic, with the logo", "Mosaico, con el logo"),
    "facets": ("MerlonFacets", "Facets", "Facetas"),
    "facets-logo": ("MerlonFacetsLogo", "Facets, with the logo", "Facetas, con el logo"),
    "cascade": ("MerlonCascade", "Cascade", "Cascada"),
    "aurora": ("MerlonAurora", "Aurora", "Aurora"),
    "dna": ("MerlonDna", "DNA", "ADN"),
    "dna-logo": ("MerlonDnaLogo", "DNA, with the M", "ADN, con la M"),
    "battlements": ("MerlonBattlements", "Battlements", "Almenas"),
    "arches": ("MerlonArches", "Arches", "Arcos"),
    "blocks": ("MerlonBlocks", "Blocks", "Bloques"),
    "emblem": ("MerlonEmblem", "Emblem", "Emblema"),
    "plumage": ("MerlonPlumage", "Plumage", "Plumaje"),
}


def draw(name, mode, path, width, samples):
    """Runs in its own process: Blender does not free everything between scenes."""
    from blender import render
    from collage import COLLAGES
    from scenes import LOGO, SCENES

    scene, _, logo = name.partition("-")
    look = (SCENES | COLLAGES)[scene](mode == "dark", *([bool(logo)] if scene in LOGO else []))
    render(path, width, width * 9 // 16, samples, **look)


def picture(source, target):
    from PIL import Image

    target.parent.mkdir(parents=True, exist_ok=True)
    Image.open(source).convert("RGB").save(target, quality=92, subsampling=0, optimize=True)


def main(arguments):
    draft = "--draft" in arguments
    names = [name for name in arguments if name != "--draft"] or list(PACKAGES)
    if unknown := set(names) - set(PACKAGES):
        sys.exit(f"unknown: {', '.join(sorted(unknown))}. There are: {', '.join(PACKAGES)}")
    for name in names:
        folder, title, spanish = PACKAGES[name]
        for mode, images in (("light", "images"), ("dark", "images_dark")):
            target = WALLPAPERS / folder / "contents" / images / "3840x2160.jpg"
            if draft:
                target = ROOT / "build" / "wallpapers" / f"{name}-{mode}.jpg"
            with tempfile.TemporaryDirectory() as temporary:
                png = Path(temporary) / "picture.png"
                size = ("960", "16") if draft else ("3840", "32")
                subprocess.run([sys.executable, __file__, "--draw", name, mode, png, *size], check=True, stdout=subprocess.DEVNULL)
                picture(png, target)
            print(target.relative_to(ROOT), flush=True)
        if not draft:
            plugin = {"Authors": [{"Name": "Merlon"}], "Id": folder, "License": "GPL-3.0-or-later", "Name": title, "Name[es]": spanish}
            (WALLPAPERS / folder / "metadata.json").write_text(json.dumps({"KPlugin": plugin}, indent=4, ensure_ascii=False) + "\n")


if __name__ == "__main__":
    if sys.argv[1:2] == ["--draw"]:
        name, mode, path, width, samples = sys.argv[2:]
        draw(name, mode, path, int(width), int(samples))
    else:
        main(sys.argv[1:])
