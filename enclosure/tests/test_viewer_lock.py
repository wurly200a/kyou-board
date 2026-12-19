"""手元の .venv(scripts/run.sh viewer-venv)の版が、イメージと同じであること(ADR-0030)。

拡張のビューアに送るのはイメージの ocp_vscode、拡張が backend を起動するのは .venv の ocp_vscode。
版がずれると、拡張が更新を勧めたり、送ったものを読めなかったりする。
"""

import re
from pathlib import Path

LOCKS = Path(__file__).resolve().parents[2] / "docker" / "enclosure"


def pins(name):
    text = (LOCKS / name).read_text()
    return dict(re.findall(r"^([a-z0-9][a-z0-9._-]*)==(\S+)", text, re.M))


def test_viewer_venv_uses_the_same_versions_as_the_image():
    image, viewer = pins("requirements.txt"), pins("viewer-requirements.txt")
    for name in ("ocp-vscode", "nanocct"):
        assert name in viewer, name
    differ = {n: (v, image.get(n)) for n, v in viewer.items() if image.get(n) != v}
    assert not differ, f"viewer .venv と image で版が違う: {differ}"
