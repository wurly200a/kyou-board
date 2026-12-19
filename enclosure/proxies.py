"""筐体に入るもの(ブレッドボードと部品)の簡単な形。筐体と重ならないかを確かめるのに使う。

位置は docs/hw/breadboard.toml の穴から、大きさは enclosure/parts.toml から決める。形は外形を包む箱と円柱だけ。
"""

from __future__ import annotations

from build123d import Box, Cylinder, Part, Pos

from .breadboard import hole, load_layout, parts_by_ref, pin_holes
from .spec import Spec


def _box(x0: float, x1: float, y0: float, y1: float, z0: float, z1: float) -> Part:
    return Pos((x0 + x1) / 2, (y0 + y1) / 2, (z0 + z1) / 2) * Box(x1 - x0, y1 - y0, z1 - z0)


def _center(spec: Spec, holes: list[str]) -> tuple[float, float]:
    pts = [hole(spec, h) for h in holes]
    return sum(p[0] for p in pts) / len(pts), sum(p[1] for p in pts) / len(pts)


def build(spec: Spec, layout: dict | None = None) -> dict[str, Part]:
    refs = parts_by_ref(layout or load_layout())
    w, d, top = spec["breadboard.size"]
    out: dict[str, Part] = {"breadboard": _box(0, w, 0, d, 0, top)}

    # ESP32: ピン 1〜19 は下側の段、20〜38 は上側の段(breadboard.toml の pin_rows)
    rows = refs["U1"]["pin_rows"]
    lower = next(r for r in rows if r["pins"][0] == 1)
    upper = next(r for r in rows if r is not lower)
    x1, y_low = hole(spec, lower["start"])
    _, y_up = hole(spec, upper["start"])
    x19 = x1 + (lower["pins"][1] - lower["pins"][0]) * spec["breadboard.pitch"]
    ym, half = (y_low + y_up) / 2, spec["esp32.width"] / 2
    bx0, bx1 = x1 - spec["esp32.left_of_pin1"], x19 + spec["esp32.right_of_pin19"]
    pz = top + spec["esp32.pcb_z"]
    pcb = _box(bx0, bx1, ym - half, ym + half, top, pz + spec["esp32.pcb_thickness"])
    mx, my = spec["esp32.module_size"]
    module = _box(bx0, bx0 + mx, ym - my / 2, ym + my / 2, pz, top + spec["esp32.module_top"])
    ux, uy, uz = spec["esp32.usb_size"]
    usb = _box(bx1 - ux, bx1, ym - uy / 2, ym + uy / 2, pz + spec["esp32.pcb_thickness"],
               pz + spec["esp32.pcb_thickness"] + uz)
    out["esp32"] = pcb + module + usb

    # OLED: ピンの列の中心から、モジュールが下へ広がる
    cx, cy = _center(spec, pin_holes(refs["J1"]))
    sx, sy = spec["oled.size"]
    ytop = cy + spec["oled.pins_from_top"]
    out["oled"] = _box(cx - sx / 2, cx + sx / 2, ytop - sy, ytop, top + spec["oled.pcb_z"], top + spec["oled.top"])

    bx, by, bz = spec["tact.body"]
    for ref in ("SW1", "SW2"):
        cx, cy = _center(spec, pin_holes(refs[ref]))
        body = _box(cx - bx / 2, cx + bx / 2, cy - by / 2, cy + by / 2, top, top + bz)
        h = spec["tact.top"] - bz
        out[ref.lower()] = body + Pos(cx, cy, top + bz + h / 2) * Cylinder(spec["tact.actuator_diameter"] / 2, h)

    for ref, name in (("D1", "led"), ("R1", "resistor")):
        cx, cy = _center(spec, pin_holes(refs[ref]))
        h = spec[f"{name}.top"]
        out[name] = Pos(cx, cy, top + h / 2) * Cylinder(spec[f"{name}.diameter"] / 2, h)
    return out
