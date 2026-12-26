"""コミット済みの線画(docs/images/enclosure/)が、今のコードと寸法から作り直したものと同じこと(REQ-115: 見た目を手元と CI で作れる)。

違ったら scripts/run.sh enclosure で書き直し、差分を見てからコミットする。
"""

import pytest

from enclosure import model, proxies, scenes, views
from enclosure.spec import Spec


@pytest.fixture(scope="module")
def written(tmp_path_factory):
    spec = Spec.load()
    out = tmp_path_factory.mktemp("views")
    contents = proxies.build(spec)
    parts = model.build(spec, contents)
    return [*views.write(parts, out), *scenes.write(spec, parts, contents, out)]


def test_req115_committed_views_match_the_model(written):
    committed = sorted(p.name for p in views.IMAGES.glob("*.svg"))
    assert committed == sorted(p.name for p in written)
    for path in written:
        assert (views.IMAGES / path.name).read_bytes() == path.read_bytes(), f"{path.name} が違う: scripts/run.sh enclosure で書き直す"
