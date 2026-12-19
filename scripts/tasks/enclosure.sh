#!/usr/bin/env bash
# desc: 筐体のモデルを作り、部品ごとの STEP・STL を build/enclosure/ に、線画の SVG を docs/images/enclosure/ に書く(REQ-115、ADR-0030)
set -euo pipefail
source "$REPO_ROOT/scripts/lib/enclosure.sh"
cd "$REPO_ROOT"
in_enclosure python -m enclosure build build/enclosure
in_enclosure python -m enclosure views
