#!/usr/bin/env bash
# desc: README の置き方の図と成果物の小さい画像(背景が白の PNG)を docs/images/readme/ に作り直す: 回路図・配置図・筐体の SVG と、設計書の PDF のページ(先に scripts/run.sh doc)。手元の google-chrome と poppler・ImageMagick を使う。CI には入れない
set -euo pipefail
cd "$REPO_ROOT"
out=docs/images/readme
pdf=build/doc/kyou-board-architecture.pdf
# 設計書から並べるページ(表紙、システム構成、回路図、筐体、画面)。章が増えてずれたら変える
pages="${README_DOC_PAGES:-1 4 8 10 13}"
chrome="${CHROME:-google-chrome}"
for t in "$chrome" pdftoppm convert montage; do
  command -v "$t" >/dev/null || { echo "$t がありません" >&2; exit 1; }
done
[[ -f $pdf ]] || { echo "$pdf がありません。先に scripts/run.sh doc を実行してください" >&2; exit 1; }
tmp=$(mktemp -d); trap 'rm -rf "$tmp"' EXIT
mkdir -p "$out"

# SVG を白い背景で 1200 px の幅に描き、余白を詰める(GitHub のダークモードでも線が見えるように)。
# 3 つ目の引数が whole なら詰めない(並べる図の縮尺と枠をそろえるため)
svg_png() {
  local src=$1 dst=$2 fit=${3:-trim} w=1200 h
  h=$(python3 -I - "$src" "$w" <<'EOF'
import re, sys
head = open(sys.argv[1], encoding="utf-8").read(4000)
m = re.search(r'viewBox="([-\d.e]+)[ ,]+([-\d.e]+)[ ,]+([\d.e]+)[ ,]+([\d.e]+)"', head)
if m:
    vw, vh = float(m[3]), float(m[4])
else:
    vw, vh = (float(re.search(rf'{k}="([\d.]+)', head)[1]) for k in ("width", "height"))
print(int(int(sys.argv[2]) * vh / vw) + 1)
EOF
)
  [[ $fit != whole ]] || h=$((h - 1))  # 端に白い線が出ないように、切り上げの 1 px を除く
  cp "$src" "$tmp/in.svg"
  printf '<html><body style="margin:0;background:#fff"><img src="in.svg" style="display:block;width:%spx"></body></html>' "$w" > "$tmp/in.html"
  "$chrome" --headless=new --disable-gpu --no-sandbox --hide-scrollbars --screenshot="$tmp/shot.png" \
    --window-size="$w,$h" "file://$tmp/in.html" >/dev/null 2>&1
  if [[ $fit == whole ]]; then
    convert "$tmp/shot.png" -strip "$dst"
  else
    convert "$tmp/shot.png" -trim +repage -bordercolor white -border 24 -strip "$dst"
  fi
  echo "$dst"
}
svg_png docs/images/schematic/kyou-board.svg "$out/schematic.png"
svg_png docs/images/breadboard/kyou-board.svg "$out/breadboard.png"
svg_png docs/images/enclosure/case-exploded.svg "$out/enclosure.png"
for p in stand magnet wall; do
  svg_png "docs/images/enclosure/place-$p.svg" "$out/place-$p.png" whole
done

# 設計書: 選んだページを並べる(枠を付ける)
for p in $pages; do
  pdftoppm -f "$p" -l "$p" -r 60 -png -singlefile "$pdf" "$tmp/page-$(printf %03d "$p")"
done
montage "$tmp"/page-*.png -tile x1 -geometry +12+12 -background '#e8e8e8' -bordercolor '#999999' -border 1 "$tmp/doc.png"
convert "$tmp/doc.png" -strip "$out/design-doc.png"
echo "$out/design-doc.png (pages: $pages)"
git status --short "$out"
