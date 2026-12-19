"""寸法の出どころ(REQ-115: 寸法の値に出どころが書いてある)。"""

import pytest

from enclosure.spec import Spec, parse


def test_req115_every_dimension_has_a_source():
    spec = Spec.load()  # 出どころのない値があれば parse が失敗する
    assert spec.dims


@pytest.mark.parametrize("raw", [
    {"a": {"x": {"value": 1.0}}},
    {"a": {"x": {"value": 1.0, "source": "photo"}}},
    {"a": {"x": {"value": 1.0, "source": "estimate:"}}},
    {"a": {"x": 1.0}},
])
def test_req115_value_without_a_valid_source_is_rejected(raw):
    with pytest.raises(ValueError):
        parse(raw)


def test_lists_become_tuples():
    d = parse({"a": {"x": {"value": [1, 2], "source": "design:test"}}})
    assert d["a.x"].value == (1.0, 2.0)
