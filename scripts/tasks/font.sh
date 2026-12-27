#!/usr/bin/env bash
# desc: 画面のフォント(src/ui/fonts/kyou_font_12.c)を作り直す。入れる字(scripts/lib/font_chars.py)か道具を変えたら実行してコミットする(ADR-0033)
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

python3 -I scripts/lib/font_chars.py "$out.chars"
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
# 行の高さは 14 px に固定する(4 行の配置の前提)。罫線などの背の高い記号に合わせて 15 px になり、字が 1 px ずれるため
s, n = re.subn(r"\.line_height = \d+,(\s*)\.base_line = \d+,", r".line_height = 14,\1.base_line = 3,", re.sub(r"/\*.*?\*/", "", s, flags=re.S))
assert n == 1, "line_height / base_line not found"
# 約 7,000 字あるので、コメントと空白を落として小さくする(字ごとのバイトは変わらない)
s = re.sub(r"\b0x([0-9a-f]+),\s+(?=0x)", r"0x\1,", s)
s = re.sub(r"\n\s*\n+", "\n", s)
s = re.sub(r"[ \t]+\n", "\n", s)
# 1 行が長すぎる行を折る
s = "\n".join(re.sub(r"(.{1,150},)(?=.)", r"\1\n", l) if len(l) > 160 else l for l in s.split("\n"))
s = "/* 生成物(scripts/run.sh font)。手で書き換えない。元のフォントとライセンスは src/ui/fonts/README.md */\n" + s
open(p, "w", encoding="utf-8").write(s)
PY
echo "font: $out.c ($(wc -c < "$out.c") bytes), $(tr -d '\n' < "$out.chars" | wc -m) non-ASCII chars"
