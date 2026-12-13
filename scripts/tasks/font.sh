#!/usr/bin/env bash
# desc: 画面のフォント(src/ui/fonts/kyou_font_12.c)を作り直す。字を足したら実行してコミットする(ADR-0025)
#   元: PixelMplus12-Regular(zip を取って SHA-256 で確かめる)。道具: lv_font_conv(node のコンテナ。版を固定)
set -euo pipefail
cd "$REPO_ROOT"
PM_URL="https://github.com/itouhiro/PixelMplus/releases/download/v1.0.0/PixelMplus-20130602.zip"
PM_SHA256="ca4b5eecc9cf869e85d480000084ecc0fb24c16fc8b37b4046145ecd642fae11"
PM_TTF="PixelMplus-20130602/PixelMplus12-Regular.ttf"
LV_FONT_CONV="lv_font_conv@1.5.3"
NODE_IMAGE="node:22-alpine"
w=build/font; mkdir -p "$w"
out=src/ui/fonts/kyou_font_12

python3 -I scripts/lib/font_chars.py "$REPO_ROOT" "$out.chars"
if [[ ! -f "$w/pm.zip" ]] || ! echo "$PM_SHA256  $w/pm.zip" | sha256sum -c --quiet - 2>/dev/null; then
  curl -fsSL -o "$w/pm.zip" "$PM_URL"
fi
echo "$PM_SHA256  $w/pm.zip" | sha256sum -c --quiet - || { echo "font: PixelMplus の zip の SHA-256 が違う" >&2; exit 1; }
python3 -I -c 'import sys,zipfile; open(sys.argv[3],"wb").write(zipfile.ZipFile(sys.argv[1]).read(sys.argv[2]))' "$w/pm.zip" "$PM_TTF" "$w/PixelMplus12-Regular.ttf"

sym=$(tr -d '\n' < "$out.chars")
docker run --rm -u "$(id -u):$(id -g)" -e HOME=/tmp -e npm_config_cache=/tmp/npm -e npm_config_update_notifier=false \
  -v "$REPO_ROOT":/w -w /w "$NODE_IMAGE" \
  npx -y "$LV_FONT_CONV" --no-compress --bpp 1 --size 12 --font "$w/PixelMplus12-Regular.ttf" \
  -r 0x20-0x7e --symbols "$sym" --format lvgl --lv-font-name kyou_font_12 -o "$out.c"
# LVGL の include は、ホストとファームウェアで同じ "lvgl.h" にする
python3 -I - "$out.c" <<'PY'
import re, sys
p = sys.argv[1]
s = open(p, encoding="utf-8").read()
s = re.sub(r'#ifdef LV_LVGL_H_INCLUDE_SIMPLE\n#include "lvgl.h"\n#else\n#include "lvgl/lvgl.h"\n#endif', '#include "lvgl.h"', s, count=1)
s = "/* 生成物(scripts/run.sh font)。手で書き換えない。元のフォントとライセンスは src/ui/fonts/README.md */\n" + s
open(p, "w", encoding="utf-8").write(s)
PY
echo "font: $out.c ($(wc -c < "$out.c") bytes), $(tr -d '\n' < "$out.chars" | wc -m) non-ASCII chars"
