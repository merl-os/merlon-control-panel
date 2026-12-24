#!/usr/bin/env python3
"""Genera en distro/rootfs los esquemas de colores y el estilo de Plasma de la distribución.

    distro/tools/theme.py

Los dos salen de este fichero: para cambiar un color o una medida se edita aquí y se repite.
"""

from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent / "rootfs" / "usr" / "share"


def rgb(value: str) -> str:
    return ",".join(str(int(value[i : i + 2], 16)) for i in (0, 2, 4))


# --- Colores ------------------------------------------------------------------------------

LIGHT = dict(
    accent="0067C0", on_accent="FFFFFF", text="1B1B1B", dim="5D5D5D", link="003E92", visited="6B3FA0",
    negative="C42B1C", neutral="9D5D00", positive="0F7B0F",
    window="F3F3F3", window2="EBEBEB", view="FFFFFF", view2="F9F9F9", button="FBFBFB", button2="F5F5F5",
    header="F3F3F3", header2="EBEBEB", header_off="F3F3F3", tooltip="F9F9F9", selection2="CCE1F3",
)  # fmt: skip
DARK = dict(
    accent="4CC2FF", on_accent="000000", text="FFFFFF", dim="B4B4B4", link="99EBFF", visited="C5A6F0",
    negative="FF99A4", neutral="FCE100", positive="6CCB5F",
    window="202020", window2="1A1A1A", view="272727", view2="2D2D2D", button="2D2D2D", button2="323232",
    header="202020", header2="1A1A1A", header_off="202020", tooltip="2C2C2C", selection2="17435A",
)  # fmt: skip


def group(name: str, c: dict, background: str, alternate: str, **changes: str) -> str:
    c = c | changes
    return f"""[{name}]
BackgroundAlternate={rgb(alternate)}
BackgroundNormal={rgb(background)}
DecorationFocus={rgb(c['accent'])}
DecorationHover={rgb(c['accent'])}
ForegroundActive={rgb(c['active'] if 'active' in c else c['accent'])}
ForegroundInactive={rgb(c['dim'])}
ForegroundLink={rgb(c['link'])}
ForegroundNegative={rgb(c['negative'])}
ForegroundNeutral={rgb(c['neutral'])}
ForegroundNormal={rgb(c['text'])}
ForegroundPositive={rgb(c['positive'])}
ForegroundVisited={rgb(c['visited'])}
"""


def scheme(ident: str, name: str, name_es: str, c: dict) -> None:
    on = c["on_accent"]
    parts = [
        """[ColorEffects:Disabled]
Color=56,56,56
ColorAmount=0
ColorEffect=0
ContrastAmount=0.65
ContrastEffect=1
IntensityAmount=0.1
IntensityEffect=2

[ColorEffects:Inactive]
ChangeSelectionColor=true
Color=112,111,110
ColorAmount=0.025
ColorEffect=2
ContrastAmount=0.1
ContrastEffect=2
Enable=false
IntensityAmount=0
IntensityEffect=0
""",
        group("Colors:Button", c, c["button"], c["button2"]),
        # Pantallas de bloqueo y de salida: oscuras también con el tema claro.
        group("Colors:Complementary", DARK, DARK["window"], DARK["window2"]),
        group("Colors:Header", c, c["header"], c["header2"]),
        group("Colors:Header][Inactive", c, c["header_off"], c["header2"]),
        group("Colors:Selection", c, c["accent"], c["selection2"], text=on, dim=on, active=on, link=on, visited=on,
              negative=on, neutral=on, positive=on),
        group("Colors:Tooltip", c, c["tooltip"], c["window"]),
        group("Colors:View", c, c["view"], c["view2"]),
        group("Colors:Window", c, c["window"], c["window2"]),
        f"""[General]
ColorScheme={ident}
Name={name}
Name[es]={name_es}
shadeSortColumn=true

[KDE]
contrast=4

[WM]
activeBackground={rgb(c['header'])}
activeBlend={rgb(c['header'])}
activeForeground={rgb(c['text'])}
inactiveBackground={rgb(c['header_off'])}
inactiveBlend={rgb(c['header_off'])}
inactiveForeground={rgb(c['dim'])}
""",
    ]  # fmt: skip
    path = ROOT / "color-schemes" / f"{ident}.colors"
    path.parent.mkdir(parents=True, exist_ok=True)
    path.write_text("\n".join(parts))


# --- Estilo de Plasma ---------------------------------------------------------------------
#
# Cada superficie es un marco de KSvg: nueve piezas que se estiran, con nombre fijo. Los
# colores son los del esquema (clases ColorScheme-*), así que vale para claro y oscuro. Lo que
# no está aquí lo pone el estilo de serie, Brisa.

STYLE = ROOT / "plasma" / "desktoptheme" / "plasmacenter"
SHADOW = 20  # lo que sobresale la sombra de menús y paneles emergentes
CSS = """<style id="current-color-scheme" type="text/css">
.ColorScheme-Text { color:#1b1b1b; }
.ColorScheme-Background { color:#f3f3f3; }
.ColorScheme-ViewBackground { color:#ffffff; }
.ColorScheme-Highlight { color:#0067c0; }
.ColorScheme-NeutralText { color:#9d5d00; }
.ColorScheme-PositiveText { color:#0f7b0f; }
</style>"""


class Sheet:
    """Un SVG con las piezas de varios marcos, una debajo de otra."""

    def __init__(self) -> None:
        self.items: list[str] = [CSS]
        self.y = 0

    def place(self, ident: str, width: float, height: float, body: str) -> None:
        """Una pieza dibujada desde (0, 0); el rectángulo transparente fija su tamaño."""
        self.items.append(
            f'<g id="{ident}" transform="translate(0 {self.y})"><rect width="{width:g}" height="{height:g}" fill="#000" fill-opacity="0"/>{body}</g>'
        )
        self.y += int(height) + 4

    def hint(self, ident: str, width: float = 1, height: float = 1) -> None:
        self.items.append(f'<rect id="{ident}" x="200" y="{self.y}" width="{width:g}" height="{height:g}" fill="none"/>')
        self.y += int(height) + 4

    def margins(self, prefix: str, top: float, right: float, bottom: float, left: float, kind: str = "margin") -> None:
        for side, value in (("top", top), ("bottom", bottom)):
            self.hint(f"{prefix}hint-{side}-{kind}", 10, value)
        for side, value in (("left", left), ("right", right)):
            self.hint(f"{prefix}hint-{side}-{kind}", value, 10)

    def frame(self, prefix: str, layers: list[tuple], corner: int = 8, bottom: str = "", center: int = 16) -> None:
        """Marco de esquinas redondas. Cada capa: (clase, opacidad, radio, margen hacia dentro)."""
        n, m = corner, center
        flips = {"topleft": "", "topright": f"translate({n} 0) scale(-1 1)", "bottomleft": f"translate(0 {n}) scale(1 -1)",
                 "bottomright": f"translate({n} {n}) scale(-1 -1)"}  # fmt: skip
        for name, flip in flips.items():
            body = "".join(paint(c, o, f"M{i} {i + r}A{r} {r} 0 0 1 {i + r} {i}H{n}V{n}H{i}Z") for c, o, r, i in layers)
            self.place(f"{prefix}{name}", n, n, f'<g transform="{flip}">{body}</g>' if flip else body)
        self.place(f"{prefix}top", m, n, "".join(paint(c, o, f"M0 {i}H{m}V{n}H0Z") for c, o, _, i in layers))
        self.place(f"{prefix}bottom", m, n, "".join(paint(c, o, f"M0 0H{m}V{n - i}H0Z") for c, o, _, i in layers) + bottom)
        self.place(f"{prefix}left", n, m, "".join(paint(c, o, f"M{i} 0H{n}V{m}H{i}Z") for c, o, _, i in layers))
        self.place(f"{prefix}right", n, m, "".join(paint(c, o, f"M0 0H{n - i}V{m}H0Z") for c, o, _, i in layers))
        self.place(f"{prefix}center", m, m, "".join(paint(c, o, f"M0 0H{m}V{m}H0Z") for c, o, _, _ in layers))

    def bordered(self, prefix: str, fill: str, fill_opacity: float, radius: int, line: float) -> None:
        """Fondo con una línea de un píxel alrededor, un poco más oscura (o clara) que él."""
        n, m = 8, 16
        flips = {"topleft": "", "topright": f"translate({n} 0) scale(-1 1)", "bottomleft": f"translate(0 {n}) scale(1 -1)",
                 "bottomright": f"translate({n} {n}) scale(-1 -1)"}  # fmt: skip
        r, q = radius, radius - 1
        ring = f"M0 {r}A{r} {r} 0 0 1 {r} 0H{n}V1H{r}A{q} {q} 0 0 0 1 {r}V{n}H0Z" if r else f"M0 0H{n}V1H1V{n}H0Z"
        area = f"M0 {r}A{r} {r} 0 0 1 {r} 0H{n}V{n}H0Z" if r else f"M0 0H{n}V{n}H0Z"
        for name, flip in flips.items():
            self.place(f"{prefix}{name}", n, n, f'<g transform="{flip or "translate(0 0)"}">{paint(fill, fill_opacity, area)}{paint("Text", line, ring)}</g>')
        self.place(f"{prefix}top", m, n, paint(fill, fill_opacity, f"M0 0H{m}V{n}H0Z") + paint("Text", line, f"M0 0H{m}V1H0Z"))
        self.place(f"{prefix}bottom", m, n, paint(fill, fill_opacity, f"M0 0H{m}V{n}H0Z") + paint("Text", line, f"M0 {n - 1}H{m}V{n}H0Z"))
        self.place(f"{prefix}left", n, m, paint(fill, fill_opacity, f"M0 0H{n}V{m}H0Z") + paint("Text", line, f"M0 0H1V{m}H0Z"))
        self.place(f"{prefix}right", n, m, paint(fill, fill_opacity, f"M0 0H{n}V{m}H0Z") + paint("Text", line, f"M{n - 1} 0H{n}V{m}H{n - 1}Z"))
        self.place(f"{prefix}center", m, m, paint(fill, fill_opacity, f"M0 0H{m}V{m}H0Z"))

    def shadow(self, radius: int, strength: float, size: int = SHADOW) -> None:
        """Sombra que se difumina hacia fuera; por debajo de la ventana sigue, por las esquinas."""
        n, m = size + radius, 16
        fade = lambda t: strength * (1 - t) ** 2.4  # noqa: E731
        steps = [i / 10 for i in range(11)]
        linear = "".join(f'<stop offset="{1 - t:.2f}" stop-color="#000" stop-opacity="{fade(t):.4f}"/>' for t in reversed(steps))
        inner = radius / n
        radial = f'<stop offset="0" stop-color="#000" stop-opacity="{strength}"/>' + "".join(
            f'<stop offset="{inner + (1 - inner) * t:.4f}" stop-color="#000" stop-opacity="{fade(t):.4f}"/>' for t in steps
        )
        self.items.append(f'<defs><linearGradient id="fade-in" gradientUnits="userSpaceOnUse" x1="0" y1="0" x2="0" y2="{size}">{linear}</linearGradient>'
                          f'<linearGradient id="fade-side" gradientUnits="userSpaceOnUse" x1="0" y1="0" x2="{size}" y2="0">{linear}</linearGradient>'
                          f'<radialGradient id="fade-corner" gradientUnits="userSpaceOnUse" cx="{n}" cy="{n}" r="{n}">{radial}</radialGradient></defs>')  # fmt: skip
        # Nada por debajo de la ventana, que puede ser translúcida.
        cut = f"A{radius} {radius} 0 0 0 {size} {n}" if radius else ""
        corner = f'<path d="M0 0H{n}V{size}{cut}V{n}H0Z" fill="url(#fade-corner)"/>'
        for name, flip in {"topleft": "translate(0 0)", "topright": f"translate({n} 0) scale(-1 1)",
                           "bottomleft": f"translate(0 {n}) scale(1 -1)", "bottomright": f"translate({n} {n}) scale(-1 -1)"}.items():  # fmt: skip
            self.place(f"shadow-{name}", n, n, f'<g transform="{flip}">{corner}</g>')
        across = f'<rect width="{m}" height="{size}" fill="url(#fade-in)"/>'
        down = f'<rect width="{size}" height="{m}" fill="url(#fade-side)"/>'
        self.place("shadow-top", m, n, across)
        self.place("shadow-bottom", m, n, f'<g transform="translate(0 {n}) scale(1 -1)">{across}</g>')
        self.place("shadow-left", n, m, down)
        self.place("shadow-right", n, m, f'<g transform="translate({n} 0) scale(-1 1)">{down}</g>')
        self.place("shadow-center", m, m, "")
        self.margins("shadow-", size, size, size, size)

    def save(self, name: str) -> None:
        path = STYLE / f"{name}.svg"
        path.parent.mkdir(parents=True, exist_ok=True)
        size = self.y + 10
        path.write_text(f'<svg xmlns="http://www.w3.org/2000/svg" width="260" height="{size}" viewBox="0 0 260 {size}">\n' + "\n".join(self.items) + "\n</svg>\n")


def paint(cls: str, opacity: float, path: str) -> str:
    return f'<path class="ColorScheme-{cls}" fill="currentColor" fill-opacity="{opacity:g}" d="{path}"/>' if opacity else ""


def surface(name: str, radius: int, opacity: float, margin: int, line: float = 0.12) -> None:
    sheet = Sheet()
    sheet.bordered("", "Background", opacity, radius, line)
    sheet.margins("", margin, margin, margin, margin)
    sheet.frame("mask-", [("Text", 1, radius, 0)] if radius else [("Text", 1, 0, 0)])
    sheet.shadow(radius, 0.22)
    sheet.save(name)


def panel(name: str, opacity: float) -> None:
    sheet = Sheet()
    sheet.bordered("", "Background", opacity, 0, 0.10)
    # Con 52 px de alto quedan 44 para los botones: el icono de 32 y aire alrededor.
    sheet.margins("", 4, 4, 4, 4)
    sheet.margins("thick-", 4, 4, 4, 4)
    sheet.hint("thick-center", 10, 10)
    sheet.frame("mask-", [("Text", 1, 0, 0)])
    sheet.shadow(0, 0.10, 8)
    sheet.save(name)


def tasks() -> None:
    """Botones de la barra de tareas: recuadro redondeado y, debajo, la rayita de «abierto»."""
    sheet = Sheet()
    sheet.hint("hint-stretch-borders", 4, 4)
    plain = [("Text", 0, 4, 0)]
    # Blanco sobre claro y gris claro sobre oscuro: el fondo de las listas vale para los dos.
    over = [("Text", 0.05, 5, 0), ("ViewBackground", 0.55, 4, 1)]
    active = [("Text", 0.07, 5, 0), ("ViewBackground", 0.8, 4, 1)]

    def pill(width: float, cls: str, opacity: float) -> str:
        x = (16 - width) / 2
        return f'<rect class="ColorScheme-{cls}" fill="currentColor" fill-opacity="{opacity}" x="{x:g}" y="8" width="{width}" height="3" rx="1.5"/>'

    states = {
        "normal": (plain, pill(6, "Text", 0.45)), "minimized": (plain, pill(6, "Text", 0.45)),
        "focus": (active, pill(16, "Highlight", 1)), "hover": (over, ""),
        "normal-hover": (over, pill(6, "Text", 0.45)), "minimized-hover": (over, pill(6, "Text", 0.45)),
        "focus-hover": (active, pill(16, "Highlight", 1)),
        "attention": ([("NeutralText", 0.25, 4, 0)], pill(16, "NeutralText", 1)),
        "attention-hover": ([("NeutralText", 0.35, 4, 0)], pill(16, "NeutralText", 1)),
    }  # fmt: skip
    for name, (layers, bottom) in states.items():
        sheet.frame(f"{name}-", layers, corner=12, bottom=bottom)
        # Plasma solo usa sus tamaños de icono (22, 32, 48…): con estos márgenes sale a 32 en barras de
        # 48 a 55 px. Un poco arriba, porque la rayita también pesa.
        # Los lados son la separación entre iconos: 4 px, que se suman al alto de la barra.
        sheet.margins(f"{name}-", 3, 2, 5, 2)
    # Tan ancho como lo que lleve hecho, así que las esquinas tienen que caber en muy poco.
    line = '<rect class="ColorScheme-PositiveText" fill="currentColor" width="16" height="3"/>'
    sheet.frame("progress-", [("PositiveText", 0.12, 2, 0)], corner=3, bottom=line)
    for side in ("top", "bottom", "left", "right"):
        sheet.place(f"group-expander-{side}", 6, 6, "")
    sheet.save("widgets/tasks")


def tabs() -> None:
    """Pestaña elegida y, con el mismo dibujo, el botón del panel que tiene algo abierto."""
    sheet = Sheet()
    sheet.hint("hint-stretch-borders", 4, 4)
    n, m, r, gap = 8, 16, 4, 4  # el recuadro deja `gap` arriba y abajo, donde el panel tiene su margen
    show = lambda path: paint("Text", 0.08, path)  # noqa: E731
    for side in ("north-", "south-", "west-", "east-", ""):
        across = side not in ("west-", "east-")
        x, y = (0, gap) if across else (gap, 0)
        corner = show(f"M{x} {y + r}A{r} {r} 0 0 1 {x + r} {y}H{n}V{n}H{x}Z")
        prefix = f"{side}active-tab-"
        for name, flip in {"topleft": "translate(0 0)", "topright": f"translate({n} 0) scale(-1 1)",
                           "bottomleft": f"translate(0 {n}) scale(1 -1)", "bottomright": f"translate({n} {n}) scale(-1 -1)"}.items():  # fmt: skip
            sheet.place(prefix + name, n, n, f'<g transform="{flip}">{corner}</g>')
        sheet.place(f"{prefix}top", m, n, show(f"M0 {y}H{m}V{n}H0Z"))
        sheet.place(f"{prefix}bottom", m, n, show(f"M0 0H{m}V{n - y}H0Z"))
        sheet.place(f"{prefix}left", n, m, show(f"M{x} 0H{n}V{m}H{x}Z"))
        sheet.place(f"{prefix}right", n, m, show(f"M0 0H{n - x}V{m}H0Z"))
        sheet.place(f"{prefix}center", m, m, show(f"M0 0H{m}V{m}H0Z"))
        sheet.margins(prefix, 6, 6, 6, 6)
    sheet.save("widgets/tabbar")


def highlights() -> None:
    """Fila señalada o elegida en listas y menús de Plasma."""
    sheet = Sheet()
    sheet.hint("hint-tile-center")
    for name, opacity in (("normal", 0), ("hover", 0.06), ("selected", 0.09), ("selected+hover", 0.11)):
        sheet.frame(f"{name}-", [("Text", opacity, 4, 0)])
        sheet.margins(f"{name}-", 4, 6, 4, 6)
    sheet.save("widgets/viewitem")


def headings() -> None:
    """Cabecera y pie de los paneles emergentes: sin fondo la primera, algo más oscuro el segundo."""
    sheet = Sheet()
    sheet.hint("hint-stretch-borders")
    sheet.frame("header-", [("Text", 0, 0, 0)])
    # Llega a los bordes de la ventana: las esquinas de abajo son las suyas.
    sheet.frame("footer-", [("Text", 0.04, 7, 0)])
    sheet.items = [i.replace("7 0 0 1", "0 0 0 1") if 'id="footer-top' in i else i for i in sheet.items]
    sheet.margins("", 7, 7, 7, 7)
    sheet.save("widgets/plasmoidheading")


def style() -> None:
    for folder, opacity in (("", 0.94), ("translucent/", 0.82), ("solid/", 1), ("opaque/", 1)):
        surface(f"{folder}dialogs/background", 8, opacity, 6)
        surface(f"{folder}widgets/tooltip", 4, max(opacity, 0.94), 6)
        panel(f"{folder}widgets/panel-background", opacity)
    tasks()
    tabs()
    highlights()
    headings()
    (STYLE / "metadata.json").write_text("""{
    "KPlugin": {
        "Authors": [{ "Name": "PlasmaCenter" }],
        "Description": "Plain surfaces, rounded corners and a taskbar with indicators",
        "Description[es]": "Superficies lisas, esquinas redondeadas y barra de tareas con indicadores",
        "EnabledByDefault": true,
        "Id": "plasmacenter",
        "License": "GPL-3.0-or-later",
        "Name": "PlasmaCenter",
        "Version": "0.1.0"
    },
    "X-Plasma-API": "5.0"
}
""")
    (STYLE / "plasmarc").write_text("""[AdaptiveTransparency]
enabled=true

[BlurBehindEffect]
enabled=true

[ContrastEffect]
enabled=true
contrast=0.6
intensity=1.1
saturation=1.8

[Wallpaper]
defaultWallpaperTheme=PlasmaCenter
defaultFileSuffix=.jpg
defaultWidth=3840
defaultHeight=2160
""")


scheme("PlasmaCenterLight", "PlasmaCenter Light", "PlasmaCenter claro", LIGHT)
scheme("PlasmaCenterDark", "PlasmaCenter Dark", "PlasmaCenter oscuro", DARK)
style()
