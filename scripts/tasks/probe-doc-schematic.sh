#!/usr/bin/env bash
# desc: kicad-cli が出した回路図の SVG を pandoc + Typst の PDF に入れられるか確かめる(phase04 Step 0。先に probe-kicad)
set -euo pipefail
source "$REPO_ROOT/scripts/lib/doc.sh"
out=captures/probe-doc-schematic; mkdir -p "$out" build/probe/doc-schematic/hw
cp captures/probe-kicad/ok/svg/probe.svg build/probe/doc-schematic/hw/schematic.svg
printf '# 回路図\n\n![回路図(OLED まで)](hw/schematic.svg){width=100%%}\n\n本文。\n' > build/probe/doc-schematic/chapter.md
doc_image
in_doc --version | head -1
s=$(date +%s.%N)
in_doc build/probe/doc-schematic/chapter.md --resource-path=.:build/probe/doc-schematic -M lang=ja --pdf-engine=typst -V "mainfont=Noto Sans CJK JP" -V papersize=a4 -o "$out/schematic.pdf"
echo "pdf: $(stat -c %s "$out/schematic.pdf") bytes, $(echo "$(date +%s.%N)-$s" | bc | cut -c1-4)s"
