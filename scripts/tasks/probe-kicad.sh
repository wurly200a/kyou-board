#!/usr/bin/env bash
# desc: kicad-cli のイメージで、テキストで生成した回路図の ERC・SVG/PDF 出力を試す(phase04 Step 0)
set -uo pipefail
img=kicad/kicad:10.0.8
esp_tag=4.0.0   # espressif/kicad-libraries のリリース
out=captures/probe-kicad; rm -rf "$out"; mkdir -p "$out" build/probe/kicad
sym=build/probe/kicad/Espressif-$esp_tag.kicad_sym
[[ -f $sym ]] || curl -fsSL "https://raw.githubusercontent.com/espressif/kicad-libraries/$esp_tag/symbols/Espressif.kicad_sym" -o "$sym"
k() { docker run --rm -v "$REPO_ROOT":/w -w /w -u "$(id -u):$(id -g)" --entrypoint bash "$img" -c "$*"; }
echo "== image: $img ($(docker image inspect -f '{{.Size}}' "$img" | numfmt --to=iec))"
for mode in ok bad; do
  sch=$out/$mode/probe.kicad_sch; mkdir -p "$out/$mode"
  k "python3 scripts/probe/kicad/gen_sch.py $sym $sch $mode" || { echo "gen failed"; continue; }
  # プロジェクトのライブラリ表(Espressif のライブラリはプロジェクトに置く想定)と、空のプロジェクトファイル
  cp "$sym" "$out/$mode/Espressif.kicad_sym"
  printf '(sym_lib_table\n  (version 7)\n  (lib (name "PCM_Espressif") (type "KiCad") (uri "${KIPRJMOD}/Espressif.kicad_sym") (options "") (descr ""))\n)\n' > "$out/$mode/sym-lib-table"
  echo '{}' > "$out/$mode/probe.kicad_pro"
  echo "== ERC ($mode)"
  s=$(date +%s.%N)
  k "kicad-cli sch erc --exit-code-violations --severity-all --format report -o $out/$mode/erc.rpt $sch"; echo "exit: $? ($(echo "$(date +%s.%N)-$s" | bc | cut -c1-4)s)"
  grep -E "^\[|ERC messages|Errors|Warnings|; " "$out/$mode/erc.rpt" | head -20
done
echo "== export (ok)"
k "kicad-cli sch export svg -o $out/ok/svg $out/ok/probe.kicad_sch && kicad-cli sch export pdf -o $out/ok/probe.pdf $out/ok/probe.kicad_sch && kicad-cli sch export netlist -o $out/ok/probe.net $out/ok/probe.kicad_sch" 2>&1 | tail -3
ls -l "$out"/ok/svg "$out"/ok/*.pdf
echo "== netlist (ok)"
python3 - "$out/ok/probe.net" <<'PY'
import re,sys
t=open(sys.argv[1]).read()
for m in re.finditer(r'\(net\s*\(code "\d+"\)\s*\(name "([^"]*)"\)(.*?)\n\t\t\)',t,re.S):
    nodes=re.findall(r'\(ref "([^"]*)"\)\s*\(pin "([^"]*)"\)',m.group(2))
    if not m.group(1).startswith("unconnected"): print(m.group(1), " ".join(r+"."+p for r,p in nodes))
PY
