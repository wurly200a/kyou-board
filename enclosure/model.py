"""筐体の部品を作る: 底(tray)、蓋(lid)、スタンド(stand)。

- 底: ブレッドボードを入れ、四方を壁で囲う。右の壁に USB の口(上へ開いた切り欠き)。
  背面の板に、壁のネジに掛けるだるま穴。ブレッドボードの下の四隅に、内側から磁石を入れる四角い穴
- 底の床から立てる規制で、ブレッドボードを決まった位置に留める。壁に、蓋のツメがはまる穴
- 蓋(前面): 底の壁の上に載り、裏のふちを壁の内側に差し込み、ふちのツメで留める。ブレッドボードの上面の縁を押さえる足。OLED の窓、LED の穴、
  ESP32 のシールドの上のスリット、SW1・SW2・BOOT を押す板ばね(裏に突起)
- スタンド: 机に置く台。壁のネジと同じ形の突起に、底のだるま穴を掛ける
- 詰め物(spacer): 底の磁石の穴で、磁石の上の空きを埋める直方体(4 つ)

部品は組み立てた位置で作る(座標は enclosure/parts.toml の先頭)。印刷の向きは、底は背面を下、蓋は表を下。
"""

from __future__ import annotations

import math
from dataclasses import dataclass

from build123d import (Box, Compound, Cylinder, Location, Part, Plane, Polyline, Pos, extrude,
                       make_face)

from . import proxies as px
from .proxies import box
from .spec import Spec


@dataclass(frozen=True)
class Frame:
    """部品どうしで使う位置。"""

    x0: float  # 外形
    x1: float
    y0: float
    y1: float
    z0: float  # 背面
    rim: float  # 底の壁の上の端 = 蓋の裏
    z1: float  # 蓋の表
    ix0: float  # 底の内側
    ix1: float
    iy0: float
    iy1: float


def frame(spec: Spec, contents: dict[str, Part]) -> Frame:
    inner = [p for n, p in contents.items() if n != "usb_plug"]
    bb = Compound(children=inner).bounding_box()
    c, wall = spec["case.clearance"], spec["case.wall"]
    top = spec["breadboard.size"][2]
    floor = spec["case.back_skin"] + spec["screw.head_thickness"] + spec["case.clearance"]
    rim = top + max(spec["wires.top"], bb.max.Z - top) + spec["case.top_gap"]
    # 下の壁は、中のものより低ければ cavity_below の位置(印刷した底を使い続ける)
    ix0, ix1, iy0, iy1 = bb.min.X - c, bb.max.X + c, min(bb.min.Y - c, -spec["case.cavity_below"]), bb.max.Y + c
    return Frame(ix0 - wall, ix1 + wall, iy0 - wall, iy1 + wall, -floor, rim, rim + spec["case.lid_thickness"],
                 ix0, ix1, iy0, iy1)


def _usb_opening(spec: Spec, f: Frame) -> tuple[float, float, float]:
    """USB の口の (Y の中心, 幅, 下の端)。口は上(蓋の側)へ開いている。"""
    e = px.esp32_frame(spec)
    _, py, pz = spec["usb_plug.size"]
    m = spec["openings.usb_margin"]
    return e["ym"], py + 2 * m, e["usb_z"] - pz / 2 - m


def _restraint_spans(spec: Spec) -> dict[str, tuple[float, float]]:
    """規制と押さえの足の、壁に沿った範囲。キーは位置の名前。"""
    w, d, _ = spec["breadboard.size"]
    L = spec["restraint.rib_length"]
    # 上の角は、連結の出っ張りの手前まで
    Lt = min(L, spec["breadboard.tab_top_from_ends"] - spec["breadboard.tab_width"] / 2 - spec["case.clearance"])
    return {"top_left": (0.0, Lt), "top_right": (w - Lt, w), "top_center": (w / 2 - L / 2, w / 2 + L / 2),
            "bottom_left": (0.0, L), "bottom_center": (w / 2 - L / 2, w / 2 + L / 2),
            "left_top": (d - L, d), "left_bottom": (0.0, L)}


def ribs(spec: Spec, f: Frame) -> Part:
    """底の床から立てる規制。壁からブレッドボードの縁(すき間 gap)まで。上の 2 つの角と上の中心は上の壁、
    左の 2 つの角は左の壁、左下の角と下の中心は下の壁から。"""
    w, d, _ = spec["breadboard.size"]
    g, zt = spec["restraint.gap"], spec["restraint.rib_top"]
    sp = _restraint_spans(spec)
    out = []
    for k in ("top_left", "top_right", "top_center"):
        a, b = sp[k]
        out.append(box(a, b, d + g, f.iy1 + 0.01, -0.01, zt))
    for k in ("bottom_left", "bottom_center"):
        a, b = sp[k]
        out.append(box(a, b, f.iy0 - 0.01, -g, -0.01, zt))
    for k in ("left_top", "left_bottom"):
        a, b = sp[k]
        out.append(box(f.ix0 - 0.01, -g, a, b, -0.01, zt))
    part = out[0]
    for o in out[1:]:
        part += o
    return part


def feet(spec: Spec, f: Frame) -> Part:
    """蓋から下ろし、ブレッドボードの上面の縁を押さえる足(すき間 gap)。左下は OLED が上にあるので置かない。"""
    w, d, top = spec["breadboard.size"]
    g, inset = spec["restraint.gap"], spec["restraint.foot_inset"]
    sp = _restraint_spans(spec)
    z0 = top + g
    out = [box(*sp[k], d - inset, f.iy1, z0, f.rim + 0.01) for k in ("top_left", "top_right", "top_center")]
    out.append(box(*sp["bottom_center"], f.iy0, inset, z0, f.rim + 0.01))
    part = out[0]
    for o in out[1:]:
        part += o
    return part


def snaps(spec: Spec, f: Frame) -> list[tuple[str, float, float, float]]:
    """ツメの (壁, X の中心, 斜めの面の下の端の Z, 引っ掛かる面の Z)。"""
    w = spec["breadboard.size"][0]
    _, lh = spec["case.lip"]
    _, hh, _ = spec["snap.hook"]
    zb = f.rim - lh + spec["snap.from_lip_bottom"]
    return ([("top", r * w, zb, zb + hh) for r in spec["snap.top_x"]]
            + [("bottom", r * w, zb, zb + hh) for r in spec["snap.bottom_x"]])


def _hook(spec: Spec, f: Frame, side: str, x: float, zb: float, zc: float) -> Part:
    """ふちの外の面のツメ。下が斜め(差し込むとふちが内へ曲がる)、上が平ら(壁の穴の上の縁に掛かる)。"""
    hw, _, out = spec["snap.hook"]
    g = spec["case.fit"]
    if side == "top":
        y0, sgn = f.iy1 - g, 1
    else:
        y0, sgn = f.iy0 + g, -1
    pts = [(y0 - sgn * 0.01, zb), (y0 + sgn * out, zc), (y0 - sgn * 0.01, zc), (y0 - sgn * 0.01, zb)]
    face = make_face(Polyline(*pts))
    return Pos(x, 0, 0) * extrude(Plane.YZ * face, amount=hw / 2, both=True)


def keyhole_center(spec: Spec, f: Frame) -> tuple[float, float]:
    return (f.x0 + f.x1) / 2, spec["keyhole.center_y"]


def tray(spec: Spec, f: Frame) -> Part:
    part = box(f.x0, f.x1, f.y0, f.y1, f.z0, f.rim) - box(f.ix0, f.ix1, f.iy0, f.iy1, 0, f.rim + 1)

    # ブレッドボードの規制
    part += ribs(spec, f)

    # 蓋のツメがはまる穴: 壁を貫く
    hw, _, _ = spec["snap.hook"]
    hc = spec["snap.hole_clearance"]
    for side, x, zb, zc in snaps(spec, f):
        y0, y1 = (f.iy1 - 1, f.y1 + 1) if side == "top" else (f.y0 - 1, f.iy0 + 1)
        part -= box(x - hw / 2 - hc, x + hw / 2 + hc, y0, y1, zb - hc, zc + hc / 3)

    # USB の口: 右の壁を、プラグの高さから上の端まで切り欠く
    uy, uw, uz0 = _usb_opening(spec, f)
    part -= box(f.ix1 - 1, f.x1 + 1, uy - uw / 2, uy + uw / 2, uz0, f.rim + 1)

    # だるま穴: 丸い穴(頭が通る)は背面の板を貫く。溝(首が滑る)は背面の板だけ。
    # 溝の内側(背面の板より上)は、頭が入る深さで、丸い穴と同じ幅にくりぬく(上はブレッドボードの下面で、内側へ開く)
    kx, ky = keyhole_center(spec, f)
    rh = spec["screw.head_diameter"] / 2 + spec["keyhole.head_clearance"]
    rn = spec["screw.neck_diameter"] / 2 + spec["keyhole.neck_clearance"]
    travel = spec["keyhole.travel"]
    skin_top = f.z0 + spec["case.back_skin"]
    part -= Pos(kx, ky, (f.z0 + 0) / 2) * Cylinder(rh, -f.z0 + 0.02)
    part -= Pos(kx, ky + travel / 2, (f.z0 + skin_top) / 2) * Box(2 * rn, travel, spec["case.back_skin"] + 0.02)
    part -= Pos(kx, ky + travel, (f.z0 + skin_top) / 2) * Cylinder(rn, spec["case.back_skin"] + 0.02)
    pocket = box(kx - rh, kx + rh, ky, ky + travel, skin_top, 0.01) + Pos(kx, ky + travel, (skin_top + 0) / 2) * Cylinder(rh, -skin_top + 0.01)
    part -= pocket

    # 磁石の穴: ブレッドボードの下の四隅に、内側から。底に背面の薄い板(skin)を残し、磁力を通す。
    # 磁石を 1 枚入れ、上の空きに詰め物(spacer)を入れる。穴の内側の端に、ピンセットを入れる溝
    nw, nd = spec["magnets.notch"]
    for x0, y0, w, h in magnet_pockets(spec):
        part -= box(x0, x0 + w, y0, y0 + h, f.z0 + spec["magnets.skin"], 0.01)
        cx = x0 + w / 2
        ny0, ny1 = (y0 + h, y0 + h + nd) if y0 < spec["breadboard.size"][1] / 2 else (y0 - nd, y0)
        part -= box(cx - nw / 2, cx + nw / 2, ny0, ny1, f.z0 + spec["magnets.skin"], 0.01)
    return part


def magnet_pockets(spec: Spec) -> list[tuple[float, float, float, float]]:
    """磁石の穴の (x0, y0, 幅, 奥行き)。ブレッドボードの下の四隅から inset だけ内側。"""
    mx, my, _ = spec["magnet.size"]
    mc, inset = spec["magnets.clearance"], spec["magnets.inset"]
    w, d, _ = spec["breadboard.size"]
    pw, ph = mx + 2 * mc, my + 2 * mc
    return [(x, y, pw, ph) for x in (inset, w - inset - pw) for y in (inset, d - inset - ph)]


def spacer(spec: Spec, f: Frame) -> Part:
    """磁石の上の空きを埋める詰め物(4 つ印刷する)。組み立てた位置(最初の穴の、磁石の上)で作る。
    真ん中の穴に鉄の先(ドライバーなど)を差すと、下の磁石が吸い付いて取り出せる。"""
    x0, y0, w, h = magnet_pockets(spec)[0]
    c = spec["magnets.clearance"]
    z0 = f.z0 + spec["magnets.skin"] + spec["magnet.size"][2] + c
    z1 = -spec["magnets.top_gap"]
    part = box(x0 + c, x0 + w - c, y0 + c, y0 + h - c, z0, z1)
    part -= Pos(x0 + w / 2, y0 + h / 2, (z0 + z1) / 2) * Cylinder(spec["magnets.spacer_hole"] / 2, z1 - z0 + 1)
    return part


def _tongues(spec: Spec) -> dict[str, tuple[float, float, float, float]]:
    """板ばねのはりの (x0, x1, y0, y1)。3 つとも同じ大きさと向き(見た目を揃える。wurly200a の希望、会話、2026-12-20)。
    根元は下(y0)、先はボタンの中心より tip_beyond だけ上。"""
    tw, tl, _ = spec["button.tongue"]
    out = {}
    for name, (cx, cy) in px.button_centers(spec).items():
        y1 = cy + spec["button.tip_beyond"]
        out[name] = (cx - tw / 2, cx + tw / 2, y1 - tl, y1)
    return out


def slits(spec: Spec) -> list[tuple[float, float, float, float]]:
    """ESP32 のシールドの上のスリットの (x0, x1, y0, y1)。Y 向きに長く、X 向きに並べる。"""
    e = px.esp32_frame(spec)
    sw, pitch, margin = spec["openings.slit"]
    x0, x1 = e["shield_x0"] + margin, e["module_x1"] - margin
    y0, y1 = e["ym"] - e["module_half"] + margin, e["ym"] + e["module_half"] - margin
    n = int((x1 - x0 - sw) // pitch) + 1
    start = (x0 + x1) / 2 - ((n - 1) * pitch + sw) / 2
    skip = int(spec["openings.slit_skip_left"])  # 並びは変えず、左の端から抜く
    return [(start + i * pitch, start + i * pitch + sw, y0, y1) for i in range(skip, n)]


def lid(spec: Spec, f: Frame, contents: dict[str, Part]) -> Part:
    part = box(f.x0, f.x1, f.y0, f.y1, f.rim, f.z1)

    # 裏のふち: 底の壁の内側に差し込む。USB の口の上は空ける
    lt, lh = spec["case.lip"]
    g = spec["case.fit"]
    o = (f.ix0 + g, f.ix1 - g, f.iy0 + g, f.iy1 - g)
    lip = box(*o, f.rim - lh, f.rim) - box(o[0] + lt, o[1] - lt, o[2] + lt, o[3] - lt, f.rim - lh - 1, f.rim + 1)
    uy, uw, _ = _usb_opening(spec, f)
    lip -= box(o[1] - lt - 1, o[1] + 1, uy - uw / 2, uy + uw / 2, f.rim - lh - 1, f.rim + 1)
    # 中の部品(OLED など)に当たるところは、部品の上(すき間 clearance)まで浅くする
    c = spec["case.clearance"]
    for name, p in contents.items():
        if name == "usb_plug":
            continue
        bb = p.bounding_box()
        if bb.max.Z + c <= f.rim - lh:
            continue
        lip -= box(bb.min.X - c, bb.max.X + c, bb.min.Y - c, bb.max.Y + c, f.rim - lh - 1, bb.max.Z + c)
    for side, x, zb, zc in snaps(spec, f):
        lip += _hook(spec, f, side, x, zb, zc)
    part += lip
    part += feet(spec, f)

    # OLED の窓、LED の穴、スリット
    part = _oled_window(spec, f, part)
    lx, ly = px.led_center(spec)
    part -= Pos(lx, ly, (f.rim + f.z1) / 2) * Cylinder(spec["openings.led_hole"] / 2, f.z1 - f.rim + 2)
    for sx0, sx1, sy0, sy1 in slits(spec):
        part -= box(sx0, sx1, sy0, sy1, f.rim - 1, f.z1 + 1)

    # 板ばね: はりのまわりを U 字に切り、はりを裏から薄くし、先の裏に突起
    s = spec["button.slot"]
    _, _, tt = spec["button.tongue"]
    top = spec["breadboard.size"][2]
    centers = px.button_centers(spec)
    for name, (x0, x1, y0, y1) in _tongues(spec).items():
        part -= box(x0 - s, x1 + s, y0, y1 + s, f.rim - 1, f.z1 + 1) - box(x0, x1, y0 - 1, y1, f.rim - 2, f.z1 + 2)
        part -= box(x0, x1, y0, y1, f.rim - 1, f.z1 - tt)
        cx, cy = centers[name]
        nub_end = top + px.button_top(spec, name) + spec["button.nub_gap"]
        h = f.z1 - tt - nub_end
        part += Pos(cx, cy, nub_end + h / 2) * Cylinder(spec["button.nub_diameter"] / 2, h + 0.01)
    return part


def _oled_window(spec: Spec, f: Frame, part: Part) -> Part:
    """OLED の窓。上と下は、ガラスの面で光る部分のふちを通る斜めの面(漏斗の形)で、蓋の表へ向かって開く。
    斜めの面は、蓋の裏から下へ下ろす羽根(ガラスの clearance 上まで)に続く。左と右は垂直(右隣に LED があるので)。"""
    m = spec["openings.window_margin"]
    ax0, ax1, ay0, ay1 = px.oled_active(spec)
    xa, xb, ya, yb = ax0 - m, ax1 + m, ay0 - m, ay1 + m
    ang, ft = spec["openings.window_flap"]
    k = math.tan(math.radians(ang))
    zg = spec["breadboard.size"][2] + spec["oled.top"]  # ガラスの上面
    zb = zg + spec["case.clearance"]  # 羽根の下の端
    cx, hx = (xa + xb) / 2, (xb - xa) / 2

    def prism(pts: list[tuple[float, float]], half: float) -> Part:
        return Pos(cx, 0, 0) * extrude(Plane.YZ * make_face(Polyline(*pts, pts[0])), amount=half, both=True)

    # 羽根: 蓋の裏から zb まで。外側の面は垂直
    reach = (f.rim - zg) * k + ft
    for y0, y1 in ((ya - reach, ya), (yb, yb + reach)):
        part += box(xa, xb, y0, y1, zb, f.rim + 0.01)
    # 漏斗の形の切り抜き: ガラスの面で (ya, yb)、上へ k の傾きで開く
    zt = f.z1 + 1
    pts = [(ya, zb - 1), (yb, zb - 1), (yb, zg), (yb + (zt - zg) * k, zt), (ya - (zt - zg) * k, zt), (ya, zg)]
    part -= prism(pts, hx)
    # OLED と LED の間の仕切り: 窓の右の縁から下ろし、羽根と同じ高さ(ガラスの clearance 上)まで。羽根とつながり、窓の右を閉じる
    t = spec["openings.divider"]
    return part + box(xb, xb + t, ya - reach, yb + reach, zb, f.rim + 0.01)


def divider(spec: Spec) -> tuple[float, float]:
    """OLED と LED の間の仕切りの X の範囲。左の面は窓の右の縁(光る部分の右の端)と揃う。"""
    xb = px.oled_active(spec)[1] + spec["openings.window_margin"]
    return xb, xb + spec["openings.divider"]


def stand(spec: Spec, f: Frame) -> Part:
    """机に置く台。横から見た形(L 字の板と足)を X 向きに押し出し、壁のネジと同じ形の突起を付ける。

    向き: 筐体の背面を傾いた板に当て、筐体の下の端を棚に載せる。Y が前、Z が上。机の面が Z = 0。
    """
    t = math.radians(spec["stand.tilt"])
    p, wd = spec["stand.thickness"], spec["stand.width"]
    u = (-math.sin(t), math.cos(t))  # 板の表に沿って上へ
    n = (math.cos(t), math.sin(t))  # 板の表から前へ
    depth = f.z1 - f.z0  # 筐体の厚み

    def at(base, a, v):
        return base[0] + a * v[0], base[1] + a * v[1]

    _, ky = keyhole_center(spec, f)
    peg_h = ky + spec["keyhole.travel"] - f.y0 - spec["stand.peg_drop"]  # 棚から突起の中心まで(板に沿って)
    length = peg_h + spec["screw.head_diameter"] + 8
    p0 = (0.0, 0.0)  # 板の表と棚の上の面の角
    a = at(p0, length, u)
    b = at(a, -p, n)
    bmid = at(at(p0, length * 0.45, u), -p, n)
    c = at(at(p0, -p, n), -p, u)
    e = at(p0, depth + 2, n)
    d = at(e, -p, u)
    zmin = min(c[1], d[1])
    foot_back = (c[0] - spec["stand.foot_back"], zmin)
    pts = [p0, a, b, bmid, foot_back, (d[0], zmin), d, e, p0]
    pts = [(y, z - zmin) for y, z in pts]
    side = make_face(Polyline(*pts))
    part = extrude(Plane.YZ * side, amount=wd / 2, both=True)

    # 突起: 首(背面の板より少し長い)と頭。板の表から n の向きへ
    py0, pz0 = at(p0, peg_h, u)
    pz0 -= zmin
    neck = spec["case.back_skin"] + spec["stand.neck_extra"]
    head = spec["screw.head_thickness"]
    rot = Location((0, 0, 0), (math.degrees(t) - 90, 0, 0))
    for r, a0, a1 in ((spec["screw.neck_diameter"] / 2, -0.5, neck), (spec["screw.head_diameter"] / 2, neck, neck + head)):
        mid = (a0 + a1) / 2
        loc = Location((0, py0 + mid * n[0], pz0 + mid * n[1])) * rot
        part += loc * Cylinder(r, a1 - a0)
    return part


def build(spec: Spec, contents: dict[str, Part]) -> dict[str, Part]:
    f = frame(spec, contents)
    return {"tray": tray(spec, f), "lid": lid(spec, f, contents), "stand": stand(spec, f), "spacer": spacer(spec, f)}


def wall_hung(spec: Spec, contents: dict[str, Part]) -> dict[str, Part]:
    """組み立てた位置にある部品(スタンドを除く)。重なりの確かめに使う。"""
    return {k: v for k, v in build(spec, contents).items() if k != "stand"}


