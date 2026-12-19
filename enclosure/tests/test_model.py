"""筐体と中の部品(REQ-115: 筐体に収めた状態で使える)。"""

import pytest

from enclosure import model, proxies
from enclosure.spec import Spec

spec = Spec.load()
contents = proxies.build(spec)
parts = model.build(spec, contents)


def test_all_contents_are_built():
    assert set(contents) == {"breadboard", "esp32", "oled", "sw1", "sw2", "led", "resistor"}


@pytest.mark.parametrize("part", sorted(parts))
@pytest.mark.parametrize("inner", sorted(contents))
def test_req115_case_does_not_overlap_contents(part, inner):
    assert (parts[part] & contents[inner]).volume == pytest.approx(0, abs=1e-6)


def test_tray_is_one_solid():
    assert len(parts["tray"].solids()) == 1
