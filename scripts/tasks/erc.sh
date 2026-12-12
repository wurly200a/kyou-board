#!/usr/bin/env bash
# desc: 回路図の ERC(違反があれば失敗。引数で回路図を指定できる。報告は captures/erc/。REQ-112、ADR-0016)
set -uo pipefail
source "$REPO_ROOT/scripts/lib/kicad.sh"
sch="${1:-$KICAD_SCH}"
cd "$REPO_ROOT"
[[ -f "$sch" ]] || { echo "erc: 回路図がありません: $sch" >&2; exit 1; }
mkdir -p "$CAPTURE_DIR"
rpt="${CAPTURE_DIR#"$REPO_ROOT"/}/erc.rpt"
echo "erc: $sch ($KICAD_IMAGE)"
in_kicad "kicad-cli sch erc --exit-code-violations --severity-all -o '$rpt' '$sch' >/dev/null"
rc=$?
grep -vE '^\s*$' "$rpt" | sed -n '/^\*\*\*\*\*/,$p' | grep -vE '^\*{5}'
if [[ $rc -eq 0 ]]; then echo "erc: PASS"; else echo "erc: FAIL (exit $rc, report: $rpt)"; fi
exit $rc
