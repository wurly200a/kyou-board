#!/usr/bin/env bash
# desc: 筐体のモデルを確かめる: 寸法の出どころ、ブレッドボードの配置からの部品の位置、筐体と中の部品が重ならないこと(pytest。REQ-115、ADR-0030)
set -euo pipefail
source "$REPO_ROOT/scripts/lib/enclosure.sh"
cd "$REPO_ROOT"
in_enclosure python -m pytest -q -p no:cacheprovider enclosure/tests
