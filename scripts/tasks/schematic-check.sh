#!/usr/bin/env bash
# desc: コミット済みの回路図の画像(docs/images/schematic/)とガイドの接続表(docs/guide/assemble.md)が、今の回路図から出したものと同じか確かめる(違えば失敗。REQ-112、ADR-0017)
set -uo pipefail
source "$REPO_ROOT/scripts/lib/kicad.sh"
cd "$REPO_ROOT"
fresh=build/schematic-check
kicad_render "$KICAD_SCH" "$fresh" || exit 1
rc=0
if [[ ! -f "$KICAD_DOC_SVG" ]]; then echo "schematic-check: missing $KICAD_DOC_SVG"; rc=1
elif ! cmp -s "$fresh/kyou-board.doc.svg" "$KICAD_DOC_SVG"; then echo "schematic-check: differs: $KICAD_DOC_SVG"; rc=1
else echo "schematic-check: same: $KICAD_DOC_SVG"; fi
in_kicad "python3 -I scripts/lib/wiring_table.py $fresh/kyou-board.net $KICAD_WIRING_GUIDE check" || rc=1
[[ $rc -eq 0 ]] || echo "schematic-check: FAIL — run 'scripts/run.sh schematic' and commit $KICAD_DOC_SVG $KICAD_WIRING_GUIDE"
exit $rc
