"""筐体の線画(SVG)を書く。docs/images/enclosure/ にコミットし、enclosure-check が作り直して同じかを比べる(ADR-0030)。
置き方の図(place-*.svg)は scenes.py が書く。

向き(壁に掛けたとき): 正面 = 蓋の側(+Z から)、背面 = -Z から、右側面 = +X から(USB の口)、上面 = +Y から。
"""

from __future__ import annotations

from pathlib import Path

from build123d import Compound, ExportSVG, LineType, Part, Pos, Unit

from .spec import ROOT

IMAGES = ROOT / "docs" / "images" / "enclosure"

# 名前: (視点の向き, 上の向き)
DIRECTIONS = {
    "front": ((0, 0, 1), (0, 1, 0)),
    "back": ((0, 0, -1), (0, 1, 0)),
    "right": ((1, 0, 0), (0, 1, 0)),
    "top": ((0, 1, 0), (0, 0, -1)),
    "iso": ((1, -1, 1.2), (0, 0, 1)),
}


def _svg(shape, direction, up, path: Path, hidden: bool = True) -> None:
    bb = shape.bounding_box()
    c = bb.center()
    d = max(bb.size.X, bb.size.Y, bb.size.Z) * 4
    n = sum(v * v for v in direction) ** 0.5
    origin = (c.X + direction[0] / n * d, c.Y + direction[1] / n * d, c.Z + direction[2] / n * d)
    visible, hidden_lines = shape.project_to_viewport(origin, viewport_up=up, look_at=c)
    svg = ExportSVG(unit=Unit.MM, line_weight=0.25)
    svg.add_layer("visible")
    svg.add_shape(visible, layer="visible")
    if hidden:
        svg.add_layer("hidden", line_color=0xAAAAAA, line_type=LineType.ISO_DOT, line_weight=0.15)
        svg.add_shape(hidden_lines, layer="hidden")
    svg.write(str(path))


def write(parts: dict[str, Part], out: Path = IMAGES) -> list[Path]:
    out.mkdir(parents=True, exist_ok=True)
    case = Compound(children=[parts["tray"], parts["lid"]])
    written = []
    for name, (direction, up) in DIRECTIONS.items():
        path = out / f"case-{name}.svg"
        _svg(case, direction, up, path, hidden=name != "iso")
        written.append(path)
    lid_h = parts["lid"].bounding_box().size.Z
    exploded = Compound(children=[parts["tray"], Pos(0, 0, lid_h + 25) * parts["lid"]])
    path = out / "case-exploded.svg"
    _svg(exploded, (1, -1, 1.2), (0, 0, 1), path, hidden=False)
    written.append(path)
    for name, direction in (("stand-iso", (1, 1.2, 0.8)), ("stand-side", (1, 0, 0))):
        path = out / f"{name}.svg"
        _svg(parts["stand"], direction, (0, 0, 1), path, hidden=name == "stand-side")
        written.append(path)
    return written
