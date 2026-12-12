#!/usr/bin/env bash
# desc: 回路図を PDF・SVG・ネットリストに出し(build/hw/)、設計書用の SVG(docs/images/schematic/)、ガイドの接続表(docs/guide/assemble.md)、ブレッドボードの配置図(docs/images/breadboard/)を書き直す。回路図か配置(docs/hw/breadboard.toml)を変えたら実行してコミットする(ADR-0016、ADR-0017、ADR-0019)
set -euo pipefail
source "$REPO_ROOT/scripts/lib/kicad.sh"
cd "$REPO_ROOT"
sch="${1:-$KICAD_SCH}"
[[ -f "$sch" ]] || { echo "schematic: 回路図がありません: $sch" >&2; exit 1; }
kicad_render "$sch" build/hw
# 引数で別の回路図を指定したとき(試験用)は、コミットするものを書き換えない
if [[ "$sch" == "$KICAD_SCH" ]]; then
  mkdir -p "$(dirname "$KICAD_DOC_SVG")"
  cp build/hw/kyou-board.doc.svg "$KICAD_DOC_SVG"
  echo "schematic: wrote $KICAD_DOC_SVG"
  in_kicad "python3 -I scripts/lib/wiring_table.py build/hw/kyou-board.net $KICAD_WIRING_GUIDE write"
  mkdir -p "$(dirname "$KICAD_BREADBOARD_SVG")"
  in_kicad "python3 -I scripts/lib/breadboard.py $KICAD_BREADBOARD build/hw/kyou-board.net $KICAD_BREADBOARD_SVG write"
fi
ls -l build/hw
