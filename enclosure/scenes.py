"""3 通りの置き方の図(スタンド、冷蔵庫に磁石、壁のネジ)を書く。README とガイドに使う。

筐体とスタンドは model の部品そのもの。机・冷蔵庫の扉・壁などの背景は、置き方が分かるだけの簡単な形で、
ここだけで使う(STEP・STL には出ない)。3 枚とも、同じ視点・縮尺・枠で、筐体の中心が枠の中心に来る。

座標: 使うときの向き。X = 見る人から見て左、Y = 手前、Z = 上。壁と扉の面は Y = 0、机の面は Z = 0。
"""

from __future__ import annotations

import math
import re
from dataclasses import dataclass, field
from pathlib import Path

from build123d import (Compound, Cylinder, ExportSVG, GeomType, Location, Part, Plane, Pos, Rot, Unit,
                       Vector)

from .model import frame, keyhole_center, magnet_pockets
from .proxies import box, oled_active
from .spec import Spec

VIEW = (0.62, 1.0, 0.42)  # 見る向き(少し左、少し上から)
CANVAS = (208.0, 156.0)  # 枠の大きさ(mm)。3 枚で同じ
# 幅 240 px に縮めても見える太さ(1 px = 約 0.87 mm)
DEVICE, BACKGROUND, GHOST = 0.9, 0.7, 1.1

# 塗る色
WOOD, DOOR, HANDLE, PAPER, MAGNET, WALL = "#f3e6d3", "#e3ebf2", "#c9d3dc", "#ffffff", "#e5534b", "#f1f0ea"


@dataclass
class Scene:
    device: list[Part]  # 筐体とスタンド(黒)
    background: list[tuple[Part, str]]  # 机・扉・壁など(灰色の線)と、塗る色
    center: tuple[float, float, float]  # 筐体の中心
    screen: list[tuple]  # 表示の光る部分の四隅(黒く塗る)
    window: list[tuple]  # 蓋の窓の縁(表示はここからはみ出して見えない)
    ghost: list[Part] = field(default_factory=list)  # 筐体の裏に隠れているもの(青)


def _place(plane: Plane, f) -> Location:
    """model の座標から、plane に立てた筐体の座標へ。"""
    return plane.location * Pos(-(f.x0 + f.x1) / 2, -f.y0, -f.z0)


def _at(loc: Location, x: float, y: float, z: float) -> Vector:
    return (loc * Pos(x, y, z)).position


def _corners(wire) -> list[Vector]:
    """線をたどった順の点。曲がった辺は細かく分ける。"""
    pts = []
    for e in wire.order_edges():
        n = 1 if e.geom_type == GeomType.LINE else 24
        pts += [e @ (i / n) for i in range(n)]
    return pts


def _upright(spec: Spec, parts: dict[str, Part], f, tilt: float, z: float) -> tuple[Plane, list[Part]]:
    """筐体を、背面の下の端が (Y, Z) = (0, z) に来るように立てる。tilt は後ろへの傾き(度)。"""
    t = math.radians(tilt)
    plane = Plane(origin=(0, 0, z), x_dir=(-1, 0, 0), z_dir=(0, math.cos(t), math.sin(t)))
    return plane, [_place(plane, f) * parts[n] for n in ("tray", "lid")]


def _center(plane: Plane, f) -> tuple[float, float, float]:
    c = plane.from_local_coords((0, (f.y1 - f.y0) / 2, (f.z1 - f.z0) / 2))
    return c.X, c.Y, c.Z


def scenes(spec: Spec, parts: dict[str, Part], contents: dict[str, Part]) -> dict[str, Scene]:
    f = frame(spec, contents)
    t = math.radians(spec["stand.tilt"])
    # 棚の高さ: model.stand の板の角 p0 が、足の裏から p·(sin + cos) 上にある
    shelf = spec["stand.thickness"] * (math.sin(t) + math.cos(t))
    tilted, on_stand = _upright(spec, parts, f, spec["stand.tilt"], shelf)
    x0, x1, y0, y1 = oled_active(spec)
    glass_z = spec["breadboard.size"][2] + spec["oled.top"]
    glass = [(x0, y0), (x1, y0), (x1, y1), (x0, y1)]
    front = max(parts["lid"].faces().filter_by(Plane.XY), key=lambda q: (round(q.center().Z, 3), q.area))
    hole = max(front.inner_wires(), key=lambda q: q.bounding_box().size.X * q.bounding_box().size.Y)

    def seen(plane: Plane) -> tuple[list, list]:
        loc = _place(plane, f)
        return ([_at(loc, x, y, glass_z) for x, y in glass],
                [_at(loc, v.X, v.Y, v.Z) for v in _corners(hole)])

    table = box(-300, 300, -80, 66, -9, 0)
    stand = Scene([*on_stand, parts["stand"]], [(table, WOOD)], _center(tilted, f), *seen(tilted))

    flat, hung = _upright(spec, parts, f, 0, 0)
    local = _place(flat, f)
    # 冷蔵庫: 上下の扉のすき間、縦の取っ手、磁石で留めたメモ
    memo = [(box(60, 104, 0, 0.4, 18, 76), PAPER), (Pos(82, 0.6, 70) * Rot(90, 0, 0) * Cylinder(5, 0.4), MAGNET)]
    fridge = [(box(-86, 300, -60, 0, -300, -22), DOOR), (box(-86, 300, -60, 0, -16, 300), DOOR),
              (box(-78, -68, 0, 14, 6, 300), HANDLE), *memo]
    mt = spec["magnet.size"][2]
    zb = f.z0 + spec["magnets.skin"]
    magnets = [local * box(x, x + w, y, y + h, zb, zb + mt) for x, y, w, h in magnet_pockets(spec)]
    # 壁: ネジと、となりの照明のスイッチ
    wall = [(box(-300, 300, -10, 0, -300, 300), WALL), (box(-126, -74, 0, 4, -20, 84), PAPER),
            (box(-114, -86, 4, 8, 4, 60), PAPER)]
    kx, ky = keyhole_center(spec, f)
    head, out = spec["screw.head_thickness"], spec["screw.protrusion"]
    y = ky + spec["keyhole.travel"]
    screw = [local * Pos(kx, y, f.z0 + (out - head) / 2) * Cylinder(spec["screw.neck_diameter"] / 2, out - head),
             local * Pos(kx, y, f.z0 + out - head / 2) * Cylinder(spec["screw.head_diameter"] / 2, head)]
    return {"stand": stand, "magnet": Scene(hung, fridge, _center(flat, f), *seen(flat), magnets),
            "wall": Scene(hung, wall, _center(flat, f), *seen(flat), screw)}


def _project(shapes: list[Part], look_at):
    n = math.sqrt(sum(v * v for v in VIEW))
    origin = tuple(c + v / n * 1000 for c, v in zip(look_at, VIEW))
    return Compound(children=list(shapes)).project_to_viewport(origin, (0, 0, 1), look_at)[0]


def _path(points, look_at) -> str:
    """点を図の上に写した、閉じた SVG のパス。"""
    d = Vector(*VIEW).normalized()
    right = Vector(0, 0, 1).cross(d).normalized()
    up = d.cross(right)
    flat = [(Vector(*p) - Vector(*look_at)) for p in points]
    return "M" + " L".join(f"{v.dot(right) + 0.0:.3f},{v.dot(up) + 0.0:.3f}" for v in flat) + " Z"


def _fill(part: Part, color: str, look_at) -> str:
    """形の、見る側を向いた平らな面を塗る。"""
    faces = [q for q in part.faces() if q.geom_type == GeomType.PLANE and q.normal_at().dot(Vector(*VIEW)) > 1e-6]
    return "".join(f'<path d="{_path([v for v in _corners(q.outer_wire())], look_at)}" fill="{color}"/>\n' for q in faces)


def _on(edge, others) -> bool:
    mid = edge @ 0.5
    return any(o.distance_to(mid) < 1e-3 for o in others)


def write(spec: Spec, parts: dict[str, Part], contents: dict[str, Part], out: Path) -> list[Path]:
    written = []
    w, h = CANVAS
    for name, scene in scenes(spec, parts, contents).items():
        # 全体で隠れる線を消してから、背景だけの線と重なるものを背景として分ける
        alone = _project([p for p, _ in scene.background], scene.center)
        lines = _project([*scene.device, *(p for p, _ in scene.background)], scene.center)
        svg = ExportSVG(unit=Unit.MM)
        svg.add_layer("background", line_color=0x999999, line_weight=BACKGROUND)
        svg.add_layer("device", line_weight=DEVICE)
        svg.add_layer("ghost", line_color=0x1F6FEB, line_weight=GHOST)
        back = [e for e in lines if _on(e, alone)]
        svg.add_shape(back, layer="background")
        svg.add_shape([e for e in lines if e not in back], layer="device")
        if scene.ghost:
            svg.add_shape(_project(scene.ghost, scene.center), layer="ghost")
        path = out / f"place-{name}.svg"
        svg.write(str(path))
        # 枠を 3 枚で同じにする(はみ出す背景は切れる)
        text = path.read_text(encoding="utf-8")
        head = re.search(r"<svg [^>]*>", text)[0]
        fixed = re.sub(r'viewBox="[^"]*"', f'viewBox="{-w / 2} {-h / 2} {w} {h}"', head)
        fixed = re.sub(r'\bwidth="[^"]*"', f'width="{w}mm"', fixed)
        fixed = re.sub(r'\bheight="[^"]*"', f'height="{h}mm"', fixed)
        # 線の下に、背景・筐体・表示の順に塗る
        fills = "".join(_fill(p, color, scene.center) for p, color in scene.background)
        fills += "".join(_fill(p, "#ffffff", scene.center) for p in scene.device)
        fills += (f'<clipPath id="window"><path d="{_path(scene.window, scene.center)}"/></clipPath>\n'
                  f'<path d="{_path(scene.screen, scene.center)}" fill="#222222" clip-path="url(#window)"/>\n')
        group = re.search(r"<g transform=[^>]*>\n", text)[0]
        path.write_text(text.replace(head, fixed).replace(group, group + fills, 1), encoding="utf-8")
        written.append(path)
    return written
