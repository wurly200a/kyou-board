"""筐体に入るもの(ブレッドボードと部品、挿した USB のプラグ)の簡単な形。筐体と重ならないかを確かめるのに使う。

位置は docs/hw/breadboard.toml の穴(OLED はブレッドボードの縁からのはみ出し)から、大きさは enclosure/parts.toml から決める。
形は外形を包む箱と円柱だけ。
"""

from __future__ import annotations

from build123d import Box, Cylinder, Part, Pos

from .breadboard import hole, load_layout, parts_by_ref, pin_holes
from .spec import Spec


def box(x0: float, x1: float, y0: float, y1: float, z0: float, z1: float) -> Part:
    return Pos((x0 + x1) / 2, (y0 + y1) / 2, (z0 + z1) / 2) * Box(x1 - x0, y1 - y0, z1 - z0)


def _center(spec: Spec, holes: list[str]) -> tuple[float, float]:
    pts = [hole(spec, h) for h in holes]
    return sum(p[0] for p in pts) / len(pts), sum(p[1] for p in pts) / len(pts)


def esp32_frame(spec: Spec, layout: dict | None = None) -> dict[str, float]:
    """ESP32 の基板・モジュール・シールド・USB の位置(筐体の穴と口もここから決める)。"""
    refs = parts_by_ref(layout or load_layout())
    w, _, top = spec["breadboard.size"]
    rows = refs["U1"]["pin_rows"]
    lower = next(r for r in rows if r["pins"][0] == 1)  # ピン 1〜19 は下側の段
    upper = next(r for r in rows if r is not lower)
    x1, y_low = hole(spec, lower["start"])
    _, y_up = hole(spec, upper["start"])
    x0 = x1 - spec["esp32.left_of_pin1"]
    xr = w + spec["esp32.usb_overhang"]  # USB のコネクタの先 = 基板の右の端
    pcb_top = top + spec["esp32.pcb_top"]
    mx, my = spec["esp32.module_size"]
    ym = (y_low + y_up) / 2
    return {"x0": x0, "x1": xr, "ym": ym, "pcb_top": pcb_top, "module_x1": x0 + mx, "module_half": my / 2,
            "shield_x0": x0 + spec["esp32.antenna_length"], "usb_z": pcb_top + spec["esp32.usb_size"][2] / 2}


def build(spec: Spec, layout: dict | None = None) -> dict[str, Part]:
    layout = layout or load_layout()
    refs = parts_by_ref(layout)
    w, d, top = spec["breadboard.size"]

    # ブレッドボードと、連結のための出っ張り(上の縁に 2 つ、右の縁に 1 つ)
    tp, tw, th = spec["breadboard.tab_protrusion"], spec["breadboard.tab_width"], spec["breadboard.tab_height"]
    board = box(0, w, 0, d, 0, top)
    for cx in (spec["breadboard.tab_top_from_ends"], w - spec["breadboard.tab_top_from_ends"]):
        board += box(cx - tw / 2, cx + tw / 2, d, d + tp, 0, th)
    cy = d - spec["breadboard.tab_right_from_top"]
    board += box(w, w + tp, cy - tw / 2, cy + tw / 2, 0, th)
    out: dict[str, Part] = {"breadboard": board}

    # ESP32: 基板、モジュール(アンテナとシールド)、USB のコネクタ
    f = esp32_frame(spec, layout)
    half = spec["esp32.width"] / 2
    pcb0 = f["pcb_top"] - spec["esp32.pcb_thickness"]
    pcb = box(f["x0"], f["x1"], f["ym"] - half, f["ym"] + half, pcb0, f["pcb_top"])
    module = box(f["x0"], f["module_x1"], f["ym"] - f["module_half"], f["ym"] + f["module_half"],
                 f["pcb_top"], top + spec["esp32.shield_top"])
    ux, uy, uz = spec["esp32.usb_size"]
    usb = box(f["x1"] - ux, f["x1"], f["ym"] - uy / 2, f["ym"] + uy / 2, f["pcb_top"], f["pcb_top"] + uz)
    out["esp32"] = pcb + module + usb

    # 挿した USB のプラグ: コネクタの先から右へ
    px, py, pz = spec["usb_plug.size"]
    out["usb_plug"] = box(f["x1"], f["x1"] + px, f["ym"] - py / 2, f["ym"] + py / 2, f["usb_z"] - pz / 2, f["usb_z"] + pz / 2)

    # OLED: 左と下の縁からのはみ出しで置く。ピンの下(ブレッドボードの上面からモジュールの基板まで)も含める
    sx, sy = spec["oled.size"]
    ox0, oy0 = -spec["oled.overhang_left"], -spec["oled.overhang_bottom"]
    out["oled"] = box(ox0, ox0 + sx, oy0, oy0 + sy, top + spec["oled.pcb_z"], top + spec["oled.top"])

    bx, by = spec["tact.body_size"]
    bz = spec["tact.body_height"]
    for ref in ("SW1", "SW2"):
        cx, cy = _center(spec, pin_holes(refs[ref]))
        body = box(cx - bx / 2, cx + bx / 2, cy - by / 2, cy + by / 2, top, top + bz)
        h = spec["tact.top"] - bz
        out[ref.lower()] = body + Pos(cx, cy, top + bz + h / 2) * Cylinder(spec["tact.actuator_diameter"] / 2, h)

    # ESP32 の BOOT と EN のボタン: 基板の上の本体と、押す部分
    bx, by = spec["boot.body_size"]
    b0 = f["pcb_top"]
    b1 = b0 + spec["boot.body_height"]
    for name, (cx, cy) in esp32_buttons(spec, layout).items():
        body = box(cx - bx / 2, cx + bx / 2, cy - by / 2, cy + by / 2, b0, b1)
        h = top + spec["boot.top"] - b1
        out[name] = body + Pos(cx, cy, b1 + h / 2) * Cylinder(spec["boot.actuator_diameter"] / 2, h)

    for ref, name in (("D1", "led"), ("R1", "resistor")):
        cx, cy = led_center(spec, layout) if ref == "D1" else _center(spec, pin_holes(refs[ref]))
        h = spec[f"{name}.top"]
        out[name] = Pos(cx, cy, top + h / 2) * Cylinder(spec[f"{name}.diameter"] / 2, h)
    return out


def oled_active(spec: Spec) -> tuple[float, float, float, float]:
    """OLED の光る部分の (x0, x1, y0, y1)。横はモジュールの中心、縦はブレッドボードの下の縁から測った値。"""
    sx, _ = spec["oled.size"]
    aw = spec["oled.active_width"]
    cx = -spec["oled.overhang_left"] + sx / 2
    y0, y1 = spec["oled.active_y"]
    return cx - aw / 2, cx + aw / 2, y0, y1


def switch_centers(spec: Spec, layout: dict | None = None) -> dict[str, tuple[float, float]]:
    refs = parts_by_ref(layout or load_layout())
    return {ref.lower(): _center(spec, pin_holes(refs[ref])) for ref in ("SW1", "SW2")}


def esp32_buttons(spec: Spec, layout: dict | None = None) -> dict[str, tuple[float, float]]:
    """ESP32 の BOOT と EN のボタンの中心。EN は USB のコネクタの中心(Y)をはさんで BOOT の反対側。"""
    x = spec["breadboard.size"][0] - spec["boot.from_right"]
    y = spec["boot.center_y"]
    ym = esp32_frame(spec, layout)["ym"]
    return {"boot": (x, y), "en": (x, 2 * ym - y)}


def button_centers(spec: Spec, layout: dict | None = None) -> dict[str, tuple[float, float]]:
    """蓋の板ばねで押すボタン(SW1、SW2、BOOT)の中心。EN(リセット)は押さない。"""
    return {**switch_centers(spec, layout), "boot": esp32_buttons(spec, layout)["boot"]}


def button_top(spec: Spec, name: str) -> float:
    """押す部分の上面の高さ(ブレッドボードの上面から)。"""
    return spec["boot.top"] if name == "boot" else spec["tact.top"]


def oled_right(spec: Spec) -> float:
    """OLED の基板の右の縁の X。"""
    return -spec["oled.overhang_left"] + spec["oled.size"][0]


def led_center(spec: Spec, layout: dict | None = None) -> tuple[float, float]:
    """LED の中心。横は OLED の基板の右の縁からのすき間(実測)、縦はブレッドボードの穴から。"""
    _, cy = _center(spec, pin_holes(parts_by_ref(layout or load_layout())["D1"]))
    return oled_right(spec) + spec["led.gap_to_oled"] + spec["led.diameter"] / 2, cy
