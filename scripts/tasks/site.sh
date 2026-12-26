#!/usr/bin/env bash
# desc: 紹介とガイドのサイト(GitHub Pages)を build/site/ に作り、中のリンクと画像が切れていれば失敗にする(文書用コンテナ)
set -euo pipefail
source "$REPO_ROOT/scripts/lib/doc.sh"
cd "$REPO_ROOT"

# ガイドとマニュアルの Markdown がそのまま元(サイト用の写しは作らない)。載せるページの一覧は scripts/lib/site.py の PAGES
out=build/site; src=build/site-src
rm -rf "$out" "$src"; mkdir -p "$src"
doc_image
python3 -I scripts/lib/site.py list > "$src/pages.txt"
# 見出しの id は GitHub と同じ付け方(gfm_auto_identifiers)。文の途中の改行は空白にしない(east_asian_line_breaks)。
# --columns は、表の列の幅を中身に合わせるため(doc.sh と同じ)
docker run --rm -i -v "$REPO_ROOT":/work -w /work -u "$(id -u):$(id -g)" -e HOME=/tmp --entrypoint sh "$DOC_IMAGE" -euc '
  while IFS="	" read -r md frag; do
    pandoc -f gfm+gfm_auto_identifiers+east_asian_line_breaks -t html5 --columns=10000 --wrap=none "$md" -o "'"$src"'/$frag"
  done' < "$src/pages.txt"
python3 -I scripts/lib/site.py build "$src" "$out"
