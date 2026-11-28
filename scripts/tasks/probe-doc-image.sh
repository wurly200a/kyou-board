#!/usr/bin/env bash
# desc: 画面スナップショット(PNG)を pandoc + Typst の PDF に入れられるか確かめる(phase03 Step 0)
set -euo pipefail
source "$REPO_ROOT/scripts/lib/doc.sh"
out=captures/probe-doc-image; mkdir -p "$out" build/probe/doc-image
cp captures/probe-lvgl-host/screen-1.png build/probe/doc-image/screen.png
cat > build/probe/doc-image/sample.md <<'MD'
# 画面のスナップショット

![仮の画面(ホスト、128×64 を 4 倍)](build/probe/doc-image/screen.png){width=60%}

本文。
MD
doc_image
s=$(date +%s.%N)
in_doc build/probe/doc-image/sample.md --pdf-engine=typst -V "mainfont=Noto Sans CJK JP" -V papersize=a4 -o "$out/sample.pdf"
echo "pdf: $(stat -c %s "$out/sample.pdf") bytes, $(echo "$(date +%s.%N)-$s" | bc | cut -c1-4)s"
# 手書きの章から生成物を参照する形: 本文は screens/... と書き、--resource-path で build/probe/doc-image を探させる
mkdir -p build/probe/doc-image/screens && cp build/probe/doc-image/screen.png build/probe/doc-image/screens/boot.png
printf '# 章\n\n![仮の画面](screens/boot.png){width=50%%}\n' > build/probe/doc-image/chapter.md
in_doc build/probe/doc-image/chapter.md --resource-path=.:build/probe/doc-image -M lang=ja --pdf-engine=typst -V "mainfont=Noto Sans CJK JP" -o "$out/resource-path.pdf" && echo "resource-path: ok ($(stat -c %s "$out/resource-path.pdf") bytes)"
in_doc build/probe/doc-image/sample.md -t typst -o build/probe/doc-image/sample.typ && grep -n "image" build/probe/doc-image/sample.typ
