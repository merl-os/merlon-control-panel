#!/usr/bin/env python3
"""Creates the icon themes of the distribution from icons.map and the SVGs in fluent/.

    make.py <output folder>              creates <output>/PlasmaCenter and <output>/PlasmaCenter-dark
    make.py --import <icons/ folder>     copies to fluent/ those that icons.map asks for

The icons/ folder is that of the @fluentui/svg-icons npm package.
"""

import re
import shutil
import sys
from pathlib import Path

HERE = Path(__file__).resolve().parent
SOURCES = HERE / "fluent"
# Size of the KDE icon -> Fluent drawings that suit it best, in order.
SIZES = {16: (16, 20, 24), 22: (20, 24, 16), 32: (32, 28, 24, 20)}
COLOR_SIZES = {16: (16, 20), 20: (20, 24), 24: (24, 20), 48: (48, 32, 28, 24, 20)}
TEXT = {"PlasmaCenter": "#1b1b1b", "PlasmaCenter-dark": "#ffffff"}


def read_map() -> dict[str, dict[str, list[str]]]:
    sections: dict[str, dict[str, list[str]]] = {}
    current: dict[str, list[str]] = {}
    for line in (HERE / "icons.map").read_text().splitlines():
        line = line.strip()
        if not line or line.startswith("#"):
            continue
        if line.startswith("["):
            current = sections.setdefault(line.strip("[]"), {})
            continue
        glyph, *names = line.split()
        current.setdefault(glyph, []).extend(names)
    return sections


def source(glyph: str, sizes: tuple[int, ...], style: str, folder: Path = SOURCES) -> tuple[Path, int] | None:
    if glyph.endswith("_filled_"):
        glyph, style = glyph.removesuffix("_filled_"), "filled"
    for size in sizes:
        path = folder / f"{glyph.rstrip('_')}_{size}_{style}.svg"
        if path.exists():
            return path, size
    return None


def import_from(package: Path) -> None:
    shutil.rmtree(SOURCES, ignore_errors=True)
    SOURCES.mkdir()
    missing = []
    for section, glyphs in read_map().items():
        color = section.endswith("-color")
        for glyph in glyphs:
            found = {source(glyph, sizes, "color" if color else "regular", package) for sizes in (COLOR_SIZES if color else SIZES).values()}
            if None in found:
                missing.append(f"[{section}] {glyph}")
            for path, _ in filter(None, found):
                shutil.copy(path, SOURCES)
    print(f"{len(list(SOURCES.iterdir()))} dibujos copiados")
    if missing:
        sys.exit("Not in Fluent:\n  " + "\n  ".join(missing))


def body(svg: str) -> str:
    return re.sub(r"^.*?<svg[^>]*>|</svg>\s*$", "", svg, flags=re.S)


def monochrome(path: Path, drawn: int, size: int, text: str) -> str:
    """With the KDE classes, so that KDE paints it in the text colour; everyone else sees `text`."""
    # A drawing of 20 in an icon of 22 is not stretched: it gets a margin, so that it stays sharp.
    pad = (size - drawn) / 2 if drawn < size and size - drawn <= 2 else 0
    side = drawn + 2 * pad
    shapes = re.sub(r'\s(?:fill|class)="(?!none)[^"]*"', "", body(path.read_text()))
    return (f'<svg xmlns="http://www.w3.org/2000/svg" width="{size}" height="{size}" viewBox="{-pad:g} {-pad:g} {side:g} {side:g}">'
            f'<style id="current-color-scheme" type="text/css">.ColorScheme-Text{{color:{text};}}</style>'
            f'<g class="ColorScheme-Text" fill="currentColor">{shapes}</g></svg>\n')  # fmt: skip


# --- Carpetas: dibujo propio --------------------------------------------------------------

FOLDER_BACK = "M4 13a4 4 0 0 1 4-4h9.2a4 4 0 0 1 2.9 1.2l2.6 2.7a4 4 0 0 0 2.9 1.1H40a4 4 0 0 1 4 4v17a4 4 0 0 1-4 4H8a4 4 0 0 1-4-4z"
FOLDER_FRONT = "M4 20.5a3.5 3.5 0 0 1 3.5-3.5h33a3.5 3.5 0 0 1 3.5 3.5V36a4 4 0 0 1-4 4H8a4 4 0 0 1-4-4z"
YELLOW = ("#E8A317", "#C98A0C", "#FFE08A", "#FFC83D")
FOLDER_COLORS = {
    "folder": YELLOW, "folder-documents": ("#2F8FD8", "#1F6FB5", "#8FD0FA", "#4DA9EA"),
    "folder-download": ("#1E9E6A", "#157A51", "#7FE0B4", "#34BD84"), "folder-music": ("#D2552F", "#A93F1F", "#FFB08F", "#F07A4E"),
    "folder-pictures": ("#1A93B8", "#0F7291", "#86E0F5", "#35B7DA"), "folder-videos": ("#7A52C7", "#5D3AA3", "#C9AEFA", "#9B74E6"),
}  # fmt: skip
FOLDERS = {
    "folder": (None, "inode-directory folder-yellow folder-open"), "folder-documents": ("document_text", "folder-document folder-text folder-txt"),
    "folder-download": ("arrow_download", "folder-downloads"), "folder-music": ("music_note_2", "folder-sound"),
    "folder-pictures": ("image", "folder-picture folder-image folder-images"), "folder-videos": ("video", "folder-video"),
    "folder-publicshare": ("people", "folder-public folder-shared"), "folder-templates": ("document_multiple", "folder-template"),
    "folder-favorites": ("star", "folder-bookmark"), "folder-cloud": ("cloud", ""), "folder-remote": ("globe", "folder-network folder-html"),
    "folder-locked": ("lock_closed", "folder-encrypted"), "folder-games": ("games", "folder-game"), "folder-mail": ("mail", ""),
    "folder-recent": ("history", "folder-temp"), "folder-saved-search": ("search", ""), "folder-development": ("code", "folder-script folder-projects"),
}  # fmt: skip
FOLDER_GLYPHS = sorted({glyph for glyph, _ in FOLDERS.values() if glyph})


def folder(name: str, glyph: str | None) -> str:
    back, back2, front, front2 = FOLDER_COLORS.get(name, YELLOW)
    mark = ""
    if glyph:
        path, drawn = source(glyph, (16, 20, 24), "regular")
        shapes = re.sub(r'\s(?:fill|class)="(?!none)[^"]*"', "", body(path.read_text()))
        mark = f'<g transform="translate(17 21.5) scale({14 / drawn:g})" fill="{back2}" stroke="{back2}" stroke-width=".35">{shapes}</g>'
    return (f'<svg xmlns="http://www.w3.org/2000/svg" width="48" height="48" viewBox="0 0 48 48"><defs>'
            f'<linearGradient id="b" x1="0" y1="9" x2="0" y2="39" gradientUnits="userSpaceOnUse"><stop stop-color="{back}"/><stop offset="1" stop-color="{back2}"/></linearGradient>'
            f'<linearGradient id="f" x1="8" y1="17" x2="36" y2="42" gradientUnits="userSpaceOnUse"><stop stop-color="{front}"/><stop offset="1" stop-color="{front2}"/></linearGradient></defs>'
            f'<path fill="url(#b)" d="{FOLDER_BACK}"/><path fill="url(#f)" d="{FOLDER_FRONT}"/>'
            f'<path fill="#fff" fill-opacity=".45" d="M4 20.5A3.5 3.5 0 0 1 7.5 17h33a3.5 3.5 0 0 1 3.5 3.5v1a3.5 3.5 0 0 0-3.5-3.5h-33A3.5 3.5 0 0 0 4 21.5z"/>{mark}</svg>\n')  # fmt: skip


# --- Tema ---------------------------------------------------------------------------------


def alias(folder: Path, name: str, target: str) -> None:
    path = folder / f"{name}.svg"
    if not path.exists() and not path.is_symlink():
        path.symlink_to(f"{target}.svg")


def write(folder: Path, names: list[str], svg: str) -> None:
    folder.mkdir(parents=True, exist_ok=True)
    if not names:
        return
    (folder / f"{names[0]}.svg").write_text(svg)
    for name in names[1:]:
        alias(folder, name, names[0])


def make(theme: Path) -> None:
    shutil.rmtree(theme, ignore_errors=True)
    dark = theme.name.endswith("-dark")
    text = TEXT[theme.name]
    entries: list[tuple[str, int, str, str]] = []
    explicit = {n for glyphs in read_map().values() for names in glyphs.values() for n in names if n.endswith("-symbolic")}
    for section, glyphs in read_map().items():
        kind = section.removesuffix("-color")
        color = section.endswith("-color")
        for size, wanted in (COLOR_SIZES if color else SIZES).items():
            target = theme / kind / str(size)
            entries.append((f"{kind}/{size}", size, kind, "Scalable" if size == max(COLOR_SIZES if color else SIZES) else "Fixed"))
            for glyph, names in glyphs.items():
                path, drawn = source(glyph, wanted, "color" if color else "regular")
                names = [n for n in names if n not in explicit]
                if color:
                    write(target, names, path.read_text())
                else:
                    write(target, names, monochrome(path, drawn, size, text))
        if not color:
            symbolic = theme / "symbolic" / kind
            entries.append((f"symbolic/{kind}", 16, kind, "Symbolic"))
            for glyph, names in glyphs.items():
                path, drawn = source(glyph, SIZES[16], "regular")
                write(symbolic, [n if n in explicit else f"{n}-symbolic" for n in names if f"{n}-symbolic" not in explicit], monochrome(path, drawn, 16, text))

    for extra in (HERE / "own" / "actions").glob("*.svg"):
        for size in SIZES:
            (theme / "actions" / str(size) / extra.name).write_text(monochrome(extra, 20, size, text))
        (theme / "symbolic" / "actions" / f"{extra.stem}-symbolic.svg").write_text(monochrome(extra, 20, 16, text))

    places = theme / "places" / "48"
    entries.append(("places/48", 48, "places", "Places"))
    for name, (glyph, others) in FOLDERS.items():
        write(places, [name, *others.split()], folder(name, glyph))
    for extra in (HERE / "own" / "places").glob("*.svg"):
        shutil.copy(extra, places)
    alias(places, "user-trash-full", "user-trash")
    alias(places, "folder-home", "user-home")
    alias(places, "folder-desktop", "user-desktop")
    status = theme / "status" / "48"
    shutil.copy(HERE / "own" / "status" / "dialog-information.svg", status)
    for name in ("data-information", "emblem-information", "messagebox_info"):
        alias(status, name, "dialog-information")
    apps = theme / "apps" / "48"
    for extra in (HERE / "own" / "apps").glob("*.svg"):
        shutil.copy(extra, apps)
    for extra in (HERE / "own" / "preferences").glob("*.svg"):
        for size in COLOR_SIZES:
            shutil.copy(extra, theme / "preferences" / str(size))
    for name, target in (("system-file-manager", "org.kde.dolphin"), ("utilities-terminal", "org.kde.konsole"),
                         ("start-here", "start-here-plasmacenter"), ("start-here-kde", "start-here-plasmacenter")):  # fmt: skip
        alias(apps, name, target)

    # The 48 colour ones work for any size: Breeze has them in other sizes, and those would win.
    seen: dict[str, tuple[int, str, str]] = {}
    for directory, size, kind, mode in entries:
        seen[directory] = (size, kind, mode)
    index = [
        "[Icon Theme]", f"Name={'Merlon Dark' if dark else 'Merlon'}", f"Name[es]=Merlon{' oscuro' if dark else ''}",
        "Comment=Line icons from Fluent System Icons, and folders of our own", "Comment[es]=Iconos de línea de Fluent System Icons y carpetas propias",
        f"Inherits={'breeze-dark' if dark else 'breeze'}", "Example=folder", "FollowsColorScheme=true", "DisplayDepth=32",
        "DesktopDefault=48", "DesktopSizes=16,22,32,48,64,128,256", "ToolbarDefault=22", "ToolbarSizes=16,22,32,48", "MainToolbarDefault=22",
        "MainToolbarSizes=16,22,32,48", "SmallDefault=16", "SmallSizes=16,22,32,48", "PanelDefault=48", "PanelSizes=16,22,32,48,64,128,256",
        "DialogDefault=32", "DialogSizes=16,22,32,48,64,128,256", f"Directories={','.join(seen)}", "",
    ]  # fmt: skip
    contexts = {"actions": "Actions", "status": "Status", "devices": "Devices", "apps": "Applications", "preferences": "Applications", "places": "Places"}
    for directory, (size, kind, mode) in seen.items():
        index += [f"[{directory}]", f"Size={size}", f"Context={contexts[kind]}"]
        if mode == "Fixed":
            # 20 is the one of the side menus; 22 is for the drawing of 24.
            index += ["Type=Threshold", f"Threshold={1 if size == 20 else 3}"]
        else:
            smallest = {"Scalable": 28, "Places": 16, "Symbolic": 8}[mode]
            index += ["Type=Scalable", f"MinSize={smallest}", "MaxSize=512"]
        index.append("")
    (theme / "index.theme").write_text("\n".join(index))
    # The Fluent licence asks to go with every copy.
    shutil.copy(HERE / "LICENSE", theme / "LICENSE")


if len(sys.argv) == 3 and sys.argv[1] == "--import":
    import_from(Path(sys.argv[2]))
    for glyph in FOLDER_GLYPHS:
        if not source(glyph, (16, 20, 24), "regular"):
            path, _ = source(glyph, (16, 20, 24), "regular", Path(sys.argv[2]))
            shutil.copy(path, SOURCES)
elif len(sys.argv) == 2:
    for theme in TEXT:
        make(Path(sys.argv[1]) / theme)
else:
    sys.exit(__doc__)
