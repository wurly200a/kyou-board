#!/usr/bin/env bash
# desc: 回路図の SVG の出し方(図面の枠、白黒)を比べ、日時を消して決定的になるか、設計書の PDF での見え方を確かめる(phase04c Step 0)
set -euo pipefail
source "$REPO_ROOT/scripts/lib/kicad.sh"
source "$REPO_ROOT/scripts/lib/doc.sh"
cd "$REPO_ROOT"
out=captures/probe-schematic-svg; rm -rf "$out" build/probe/schematic-svg; mkdir -p "$out" build/probe/schematic-svg/hw
declare -A opts=([sheet]="" [nosheet]="--exclude-drawing-sheet" [nosheet-bw]="--exclude-drawing-sheet --black-and-white --no-background-color")
for k in sheet nosheet nosheet-bw; do
  for i in 1 2; do
    in_kicad "kicad-cli sch export svg ${opts[$k]} -o build/probe/schematic-svg/$k-$i $KICAD_SCH >/dev/null"
    # <title> の中の日時を消す
    sed -E 's#(<title>SVG Image created as [^<]* date )[^<]*(</title>)#\1\2#' build/probe/schematic-svg/$k-$i/kyou-board.svg > build/probe/schematic-svg/$k-$i.svg
  done
  same=$(cmp -s build/probe/schematic-svg/$k-1.svg build/probe/schematic-svg/$k-2.svg && echo same || echo DIFFERENT)
  printf '%-11s %8s bytes  viewBox=%s  2 回の出力(日時を消した後): %s\n' "$k" "$(stat -c %s build/probe/schematic-svg/$k-1.svg)" \
    "$(grep -o 'viewBox="[^"]*"' build/probe/schematic-svg/$k-1.svg | head -1)" "$same"
  cp build/probe/schematic-svg/$k-1.svg build/probe/schematic-svg/hw/$k.svg
done
echo "== 絵のある範囲に切り詰める(scripts/probe/kicad/svg_crop.py)"
for k in nosheet nosheet-bw; do
  python3 -I scripts/probe/kicad/svg_crop.py build/probe/schematic-svg/$k-1/kyou-board.svg build/probe/schematic-svg/hw/$k-crop.svg
  python3 -I scripts/probe/kicad/svg_crop.py build/probe/schematic-svg/$k-2/kyou-board.svg build/probe/schematic-svg/$k-crop-2.svg >/dev/null
  cmp -s build/probe/schematic-svg/hw/$k-crop.svg build/probe/schematic-svg/$k-crop-2.svg && echo "  $k-crop: 2 回の出力が同じ" || echo "  $k-crop: DIFFERENT"
done
printf '# 回路図\n\n' > build/probe/schematic-svg/chapter.md
for k in sheet nosheet-crop nosheet-bw-crop; do printf '## %s\n\n![%s](hw/%s.svg){width=100%%}\n\n' "$k" "$k" "$k" >> build/probe/schematic-svg/chapter.md; done
doc_image
in_doc build/probe/schematic-svg/chapter.md --resource-path=.:build/probe/schematic-svg -M lang=ja --pdf-engine=typst -V "mainfont=Noto Sans CJK JP" -V papersize=a4 -o "$out/chapter.pdf"
echo "pdf: $out/chapter.pdf ($(stat -c %s "$out/chapter.pdf") bytes)"
