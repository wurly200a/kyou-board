"""筐体と中の部品(REQ-115: 筐体に収めた状態で使える)。"""

import math

import pytest
from build123d import Pos

from enclosure import model, proxies
from enclosure.spec import Spec

spec = Spec.load()
contents = proxies.build(spec)
parts = model.build(spec, contents)
f = model.frame(spec, contents)
TOP = spec["breadboard.size"][2]
assembled = {k: parts[k] for k in ("tray", "lid", "spacer")}


def overlap(a, b):
    return (a & b).volume


def test_all_contents_are_built():
    assert set(contents) == {"breadboard", "esp32", "usb_plug", "oled", "sw1", "sw2", "boot", "en",
                             "led", "resistor"}


@pytest.mark.parametrize("part", sorted(assembled))
@pytest.mark.parametrize("inner", sorted(contents))
def test_req115_case_does_not_overlap_contents(part, inner):
    assert overlap(assembled[part], contents[inner]) == pytest.approx(0, abs=1e-6)


@pytest.mark.parametrize("a,b", [("tray", "lid"), ("tray", "spacer"), ("lid", "spacer")])
def test_parts_do_not_overlap_each_other(a, b):
    assert overlap(parts[a], parts[b]) == pytest.approx(0, abs=1e-6)


def test_magnet_sits_under_the_spacer_on_a_thin_skin():
    x0, y0, w, h = model.magnet_pockets(spec)[0]
    mx, my, mz = spec["magnet.size"]
    skin = f.z0 + spec["magnets.skin"]
    magnet = proxies.box(x0 + (w - mx) / 2, x0 + (w + mx) / 2, y0 + (h - my) / 2, y0 + (h + my) / 2, skin, skin + mz)
    for name in ("tray", "spacer"):
        assert overlap(parts[name], magnet) == pytest.approx(0, abs=1e-6), name
    # 背面の板は磁石の下だけ薄い。詰め物は磁石のすぐ上から、ブレッドボードを載せる面の下まで
    bb = parts["spacer"].bounding_box()
    assert bb.min.Z - (skin + mz) <= spec["magnets.clearance"] + 1e-6
    assert -spec["magnets.top_gap"] - 1e-6 <= bb.max.Z <= 0


def test_magnet_pockets_are_under_the_breadboard():
    w, d, _ = spec["breadboard.size"]
    for x0, y0, pw, ph in model.magnet_pockets(spec):
        assert 0 < x0 and x0 + pw < w and 0 < y0 and y0 + ph < d


@pytest.mark.parametrize("name", sorted(parts))
def test_each_part_is_one_solid(name):
    assert len(parts[name].solids()) == 1


@pytest.mark.parametrize("name", sorted(parts))
def test_each_part_fits_the_printer(name):
    size = parts[name].bounding_box().size
    assert max(size.X, size.Y, size.Z) < min(spec["printer.build_volume"])


def test_lid_clears_the_wires():
    # 線は、ブレッドボードの上ならどこでも wires.top までありうる。蓋の裏(突起とふちを除く)はその上
    assert f.rim - TOP >= spec["wires.top"] + spec["case.top_gap"] - 1e-6


def test_req115_buttons_reach_the_switches():
    # 板ばねの突起の先は、スイッチの軸の上 nub_gap にある(押すと届く)
    centers = proxies.button_centers(spec)
    assert set(centers) == {"sw1", "sw2", "boot"}
    for name, (cx, cy) in centers.items():
        z = TOP + proxies.button_top(spec, name)
        probe = Pos(cx, cy, z + spec["button.nub_gap"] / 2) * _thin_disk()
        assert overlap(parts["lid"], probe) == pytest.approx(0, abs=1e-6), name
        probe = Pos(cx, cy, z + spec["button.nub_gap"] + 0.1) * _thin_disk()
        assert overlap(parts["lid"], probe) > 0, name


def test_req115_buttons_are_free_to_bend():
    # はりのまわりの切れ目は、蓋の表から裏まで抜けている(はりの先の外)
    s = spec["button.slot"]
    for name, (x0, x1, y0, y1) in model._tongues(spec).items():
        gap = proxies.box(x0, x1, y1 + 0.1, y1 + s - 0.1, f.rim - 0.01, f.z1 + 0.01)
        assert overlap(parts["lid"], gap) == pytest.approx(0, abs=1e-6), name


def test_req115_en_is_covered():
    # EN(リセット)の上の蓋は、切れ目のない板のまま
    from build123d import Cylinder
    ex, ey = proxies.esp32_buttons(spec)["en"]
    plate = Pos(ex, ey, (f.rim + f.z1) / 2) * Cylinder(spec["button.nub_diameter"], f.z1 - f.rim - 0.02)
    assert overlap(parts["lid"], plate) == pytest.approx(plate.volume, rel=1e-6)


def _thin_disk():
    from build123d import Cylinder
    return Cylinder(0.5, 0.05)


def test_req115_oled_is_visible_through_the_window():
    ax0, ax1, ay0, ay1 = proxies.oled_active(spec)
    window = proxies.box(ax0 + 0.01, ax1 - 0.01, ay0 + 0.01, ay1 - 0.01, f.rim - 0.5, f.z1 + 0.5)
    assert overlap(parts["lid"], window) == pytest.approx(0, abs=1e-6)


@pytest.mark.parametrize("side", ["top", "bottom"])
def test_req115_oled_is_visible_at_an_angle(side):
    # 上か下へ、羽根の角度より少し浅く傾けて見ても、光る部分のふちが隠れない(ふちからその向きへ延ばした細い板が蓋に当たらない)
    from build123d import Plane, Polyline, extrude, make_face
    ax0, ax1, ay0, ay1 = proxies.oled_active(spec)
    k = math.tan(math.radians(spec["openings.window_flap"][0] - 1))
    zg = TOP + spec["oled.top"] + 0.01
    zt = f.z1 + 1
    y, sgn = (ay1 - 0.06, 1) if side == "top" else (ay0 + 0.01, -1)
    pts = [(y, zg), (y + 0.05, zg), (y + 0.05 + sgn * (zt - zg) * k, zt), (y + sgn * (zt - zg) * k, zt), (y, zg)]
    ray = Pos((ax0 + ax1) / 2, 0, 0) * extrude(Plane.YZ * make_face(Polyline(*pts)), amount=(ax1 - ax0) / 2 - 0.01, both=True)
    assert overlap(parts["lid"], ray) == pytest.approx(0, abs=1e-6)


def test_oled_and_led_are_divided():
    # 窓の右の縁から、羽根と同じ高さ(ガラスの clearance 上)まで仕切りがある(窓の縦の範囲)
    ay0, ay1 = proxies.oled_active(spec)[2:]
    x0, x1 = model.divider(spec)
    zb = TOP + spec["oled.top"] + spec["case.clearance"]
    probe = proxies.box(x0 + 0.01, x1 - 0.01, ay0, ay1, zb + 0.01, f.rim)
    assert overlap(parts["lid"], probe) == pytest.approx(probe.volume, rel=1e-6)
    # LED との間は、すき間 clearance 以上
    lx, _ = proxies.led_center(spec)
    assert lx - spec["led.diameter"] / 2 - x1 >= spec["case.clearance"] - 1e-6


def test_req115_led_is_visible():
    lx, ly = proxies.led_center(spec)
    from build123d import Cylinder
    hole = Pos(lx, ly, (f.rim + f.z1) / 2) * Cylinder(spec["openings.led_hole"] / 2 - 0.01, f.z1 - f.rim)
    assert overlap(parts["lid"], hole) == pytest.approx(0, abs=1e-6)


def test_shield_has_slits():
    assert len(model.slits(spec)) >= 4


def test_keyhole_takes_the_screw_and_holds_it():
    rh = spec["screw.head_diameter"] / 2 + spec["keyhole.head_clearance"]
    rn = spec["screw.neck_diameter"] / 2 + spec["keyhole.neck_clearance"]
    assert rh > spec["screw.head_diameter"] / 2 > rn > spec["screw.neck_diameter"] / 2
    # 首が背面の板を越え、頭が内側のくぼみに入る
    neck = spec["screw.protrusion"] - spec["screw.head_thickness"]
    assert neck >= spec["case.back_skin"]
    assert -f.z0 - spec["case.back_skin"] >= spec["screw.head_thickness"]


def test_stand_peg_fits_the_keyhole():
    rh = spec["screw.head_diameter"] / 2 + spec["keyhole.head_clearance"]
    assert spec["screw.head_diameter"] / 2 < rh
    assert spec["case.back_skin"] + spec["stand.neck_extra"] <= spec["screw.protrusion"] - spec["screw.head_thickness"] + 0.5


def test_stand_stands_on_the_table():
    bb = parts["stand"].bounding_box()
    assert bb.min.Z == pytest.approx(0, abs=1e-6)


@pytest.mark.parametrize("move,part", [
    ((-1, 0, 0), "tray"), ((0, -1, 0), "tray"), ((0, 1, 0), "tray"), ((1, 0, 0), "tray"), ((0, 0, 1), "lid"),
])
def test_breadboard_is_held_in_place(move, part):
    # 規制(底)と押さえの足(蓋)で、ブレッドボードは gap(右は出っ張りと壁の clearance)より動かない
    limit = spec["case.clearance"] if move == (1, 0, 0) else spec["restraint.gap"]
    d = limit + 0.05
    moved = Pos(move[0] * d, move[1] * d, move[2] * d) * contents["breadboard"]
    assert overlap(parts[part], moved) > 0


def test_lid_snaps_reach_into_the_wall_holes():
    # ツメは壁の穴に入る(蓋と底は重ならない: test_parts_do_not_overlap_each_other)。ツメは壁の内側の面より外へ出る
    _, _, out = spec["snap.hook"]
    assert out > spec["case.fit"]
    hooks = parts["lid"] & proxies.box(f.x0, f.x1, f.iy1, f.y1, f.z0, f.rim)
    assert hooks.volume > 0
    hooks = parts["lid"] & proxies.box(f.x0, f.x1, f.y0, f.iy0, f.z0, f.rim)
    assert hooks.volume > 0
