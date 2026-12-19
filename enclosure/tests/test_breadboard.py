"""breadboard.toml の穴から座標への変換。"""

import pytest

from enclosure.breadboard import hole, load_layout, parts_by_ref, pin_holes
from enclosure.spec import Spec

spec = Spec.load()


def test_columns_are_one_pitch_apart():
    (x1, y1), (x2, y2) = hole(spec, "c12"), hole(spec, "c13")
    assert x2 - x1 == pytest.approx(2.54) and y1 == y2


def test_esp32_pin_rows_are_one_inch_apart():
    # ESP32-DevKitC のピン列の間隔は 1 インチ(c 段と k 段。溝をはさむ)
    assert hole(spec, "c12")[1] - hole(spec, "k12")[1] == pytest.approx(25.4)


def test_every_part_hole_lies_on_the_breadboard():
    w, d, _ = spec["breadboard.size"]
    for part in parts_by_ref(load_layout()).values():
        for h in pin_holes(part):
            x, y = hole(spec, h)
            assert 0 < x < w and 0 < y < d, (part["ref"], h)


def test_unknown_hole_is_rejected():
    with pytest.raises(ValueError):
        hole(spec, "m3")
