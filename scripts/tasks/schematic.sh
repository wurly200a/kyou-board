#!/usr/bin/env bash
# desc: 回路図を PDF・SVG・ネットリストに出す(build/hw/。引数で回路図を指定できる。ADR-0016)
set -euo pipefail
source "$REPO_ROOT/scripts/lib/kicad.sh"
sch="${1:-$KICAD_SCH}"
cd "$REPO_ROOT"
[[ -f "$sch" ]] || { echo "schematic: 回路図がありません: $sch" >&2; exit 1; }
out=build/hw; name="$(basename "$sch" .kicad_sch)"
rm -rf "$out" && mkdir -p "$out"
in_kicad "kicad-cli sch export pdf -o $out/$name.pdf '$sch' >/dev/null && kicad-cli sch export svg -o $out '$sch' >/dev/null && kicad-cli sch export netlist -o $out/$name.net '$sch' >/dev/null"
ls -l "$out"
