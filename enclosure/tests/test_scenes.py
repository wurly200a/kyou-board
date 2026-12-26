"""置き方の図の場面が、筐体・スタンドの実際の合い方と一致すること。背景は印刷する部品に混ざらないこと。"""

import re

import pytest

from enclosure import model, proxies, scenes
from enclosure.spec import Spec

spec = Spec.load()
contents = proxies.build(spec)
parts = model.build(spec, contents)
built = scenes.scenes(spec, parts, contents)


def _volume(a, b) -> float:
    common = a & b
    return 0.0 if common is None else sum(s.volume for s in common.solids())


def test_background_is_not_a_printed_part():
    assert set(parts) == {"tray", "lid", "stand", "spacer"}


@pytest.mark.parametrize("name", ["stand", "magnet", "wall"])
def test_device_does_not_sink_into_the_background(name):
    scene = built[name]
    for device in scene.device:
        for background, _ in scene.background:
            assert _volume(device, background) == pytest.approx(0, abs=0.01)


def test_case_sits_on_the_stand():
    tray, lid, stand = built["stand"].device
    assert _volume(tray, stand) == pytest.approx(0, abs=0.01)
    assert _volume(lid, stand) == pytest.approx(0, abs=0.01)
    assert tray.distance_to(stand) == pytest.approx(0, abs=1e-3)


@pytest.mark.parametrize("name", ["magnet", "wall"])
def test_case_touches_the_vertical_surface(name):
    assert built[name].device[0].bounding_box().min.Y == pytest.approx(0, abs=1e-6)


def test_three_pictures_share_one_frame(tmp_path):
    heads = {re.search(r"<svg [^>]*>", p.read_text(encoding="utf-8"))[0]
             for p in scenes.write(spec, parts, contents, tmp_path)}
    assert len(heads) == 1
