"""筐体と中の部品(REQ-115: 筐体に収めた状態で使える)。"""

import pytest
from build123d import Pos

from enclosure import model, proxies
from enclosure.spec import Spec

spec = Spec.load()
contents = proxies.build(spec)
parts = model.build(spec, contents)
f = model.frame(spec, contents)
TOP = spec["breadboard.size"][2]
assembled = {k: parts[k] for k in ("tray", "lid")}


def overlap(a, b):
    return (a & b).volume


def test_all_contents_are_built():
    assert set(contents) == {"breadboard", "esp32", "usb_plug", "oled", "sw1", "sw2", "led", "resistor"}


@pytest.mark.parametrize("part", sorted(assembled))
@pytest.mark.parametrize("inner", sorted(contents))
def test_req115_case_does_not_overlap_contents(part, inner):
    assert overlap(assembled[part], contents[inner]) == pytest.approx(0, abs=1e-6)


def test_lid_and_tray_do_not_overlap():
    assert overlap(parts["tray"], parts["lid"]) == pytest.approx(0, abs=1e-6)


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
    for name, (cx, cy) in proxies.switch_centers(spec).items():
        probe = Pos(cx, cy, TOP + spec["tact.top"] + spec["button.nub_gap"] / 2) * _thin_disk()
        assert overlap(parts["lid"], probe) == pytest.approx(0, abs=1e-6), name
        probe = Pos(cx, cy, TOP + spec["tact.top"] + spec["button.nub_gap"] + 0.1) * _thin_disk()
        assert overlap(parts["lid"], probe) > 0, name


def _thin_disk():
    from build123d import Cylinder
    return Cylinder(0.5, 0.05)


def test_req115_oled_is_visible_through_the_window():
    ax0, ax1, ay0, ay1 = proxies.oled_active(spec)
    window = proxies.box(ax0 + 0.01, ax1 - 0.01, ay0 + 0.01, ay1 - 0.01, f.rim - 0.5, f.z1 + 0.5)
    assert overlap(parts["lid"], window) == pytest.approx(0, abs=1e-6)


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
