"""筐体の部品を作る。

phase10 Step 1b の時点では、仮の底(中の部品を包む箱を、上を開けてくりぬいたもの。右の側面に USB の口)だけ。
蓋・スタンド・板ばねのボタン・だるま穴と磁石の穴は Step 2 で作る。
"""

from __future__ import annotations

from build123d import Box, Compound, Part, Pos

from .spec import Spec


def tray(spec: Spec, proxies: dict[str, Part]) -> Part:
    bb = Compound(children=list(proxies.values())).bounding_box()
    c, wall, floor = spec["case.clearance"], spec["case.wall"], spec["case.floor"]
    x0, x1 = bb.min.X - c - wall, bb.max.X + c + wall
    y0, y1 = bb.min.Y - c - wall, bb.max.Y + c + wall
    z0, z1 = bb.min.Z - floor, bb.max.Z + c
    outer = Pos((x0 + x1) / 2, (y0 + y1) / 2, (z0 + z1) / 2) * Box(x1 - x0, y1 - y0, z1 - z0)
    ix0, ix1, iy0, iy1 = x0 + wall, x1 - wall, y0 + wall, y1 - wall
    inner = Pos((ix0 + ix1) / 2, (iy0 + iy1) / 2, (bb.min.Z + z1) / 2 + 0.5) * Box(ix1 - ix0, iy1 - iy0, z1 - bb.min.Z + 1)
    # USB の口: ESP32 の USB の前(右の壁)を、USB の高さで抜く
    ub = proxies["esp32"].bounding_box()
    _, uy, uz = spec["esp32.usb_size"]
    ym = (ub.min.Y + ub.max.Y) / 2
    usb_z = spec["breadboard.size"][2] + spec["esp32.pcb_z"] + spec["esp32.pcb_thickness"] + uz / 2
    usb = Pos(x1 - wall / 2, ym, usb_z) * Box(wall + 2, uy + 2 * c, uz + 2 * c)
    return outer - inner - usb


def build(spec: Spec, proxies: dict[str, Part]) -> dict[str, Part]:
    return {"tray": tray(spec, proxies)}
