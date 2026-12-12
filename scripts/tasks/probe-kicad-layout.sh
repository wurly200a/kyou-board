#!/usr/bin/env bash
# desc: 取り出した DevKitC のシンボルだけのライブラリと、読める形の回路図で ERC・出力を試す。CI と同じ uid 1001 でも ERC が動くか(ERC は読むだけ。出力は手元の uid。phase04b Step 0。先に probe-kicad)
set -uo pipefail
img=kicad/kicad:10.0.8
sym=build/probe/kicad/Espressif-4.0.0.kicad_sym
[[ -f $sym ]] || { echo "先に scripts/run.sh probe-kicad" >&2; exit 1; }
out=captures/probe-kicad-layout; rm -rf "$out"; mkdir -p "$out/proj"
k() { local u=$1; shift; docker run --rm -e PYTHONDONTWRITEBYTECODE=1 -v "$REPO_ROOT":/w -w /w -u "$u" --entrypoint bash "$img" -c "$*"; }
me="$(id -u):$(id -g)"

echo "== DevKitC のシンボルだけを取り出したライブラリ"
k "$me" "python3 - <<'PY'
import sys; sys.path.insert(0, 'scripts/probe/kicad')
from gen_sch import block
t = open('$sym').read()
head = t[:t.index('\n\t(symbol ')]
b = block(t, t.index('(symbol \"ESP32-DevKitC\"'))
open('$out/proj/kyou-board.kicad_sym', 'w').write(head + '\n\t' + b + '\n)\n')
PY"
ls -l "$out/proj/kyou-board.kicad_sym"
printf '(sym_lib_table\n  (version 7)\n  (lib (name "kyou-board") (type "KiCad") (uri "${KIPRJMOD}/kyou-board.kicad_sym") (options "") (descr "kyou-board"))\n  (lib (name "power") (type "KiCad") (uri "${KICAD10_SYMBOL_DIR}/power.kicad_sym") (options "") (descr ""))\n  (lib (name "Connector_Generic") (type "KiCad") (uri "${KICAD10_SYMBOL_DIR}/Connector_Generic.kicad_sym") (options "") (descr ""))\n)\n' > "$out/proj/sym-lib-table"
echo '{}' > "$out/proj/kyou-board.kicad_pro"
k "$me" "python3 scripts/probe/kicad/gen_sch_tidy.py $out/proj/kyou-board.kicad_sym kyou-board $out/proj/kyou-board.kicad_sch"

chmod -R a+rwX "$out"
erc() { # erc <uid> <HOME の扱い>
  local u=$1 h=$2 pre=""
  case $h in
    image) pre="" ;;
    tmp)   pre="export HOME=/tmp/h; mkdir -p \$HOME;" ;;
  esac
  echo "== ERC: uid $u, HOME=$h"
  k "$u" "$pre id -u; kicad-cli sch erc --exit-code-violations --severity-all -o /tmp/erc.rpt $out/proj/kyou-board.kicad_sch >/dev/null 2>/tmp/err; echo exit=\$?; sort -u /tmp/err | head -3; grep -E '^\\[|ERC messages' /tmp/erc.rpt"
}
erc "$me" image
erc 1001:1001 image
erc 1001:1001 tmp
erc 1001:127 tmp
echo "== export(手元の uid。HOME はコンテナの中の /tmp/h)"
k "$me" "export HOME=/tmp/h; mkdir -p \$HOME; kicad-cli sch export svg -o $out/svg $out/proj/kyou-board.kicad_sch && kicad-cli sch export pdf -o $out/kyou-board.pdf $out/proj/kyou-board.kicad_sch && kicad-cli sch export netlist -o $out/kyou-board.net $out/proj/kyou-board.kicad_sch" 2>&1 | tail -3
python3 - "$out/kyou-board.net" <<'PY'
import re,sys
t=open(sys.argv[1]).read()
for m in re.finditer(r'\(net\s*\(code "\d+"\)\s*\(name "([^"]*)"\)(.*?)\n\t\t\)',t,re.S):
    nodes=re.findall(r'\(ref "([^"]*)"\)\s*\(pin "([^"]*)"\)',m.group(2))
    if not m.group(1).startswith("unconnected"): print(m.group(1), " ".join(r+"."+p for r,p in nodes))
PY
echo "== KiCad が作るファイル(ERC・出力をした後のプロジェクトのフォルダー)"
ls -la "$out/proj"
