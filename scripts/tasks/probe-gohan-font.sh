#!/usr/bin/env bash
# desc: 漢字の一式(JIS 第 1 水準まで / 第 2 水準まで)を 1bit のフォントにしたときの大きさを測る(phase11 Step 0。生成物は build/ だけ)
set -euo pipefail
source "$REPO_ROOT/scripts/lib/builder.sh"
cd "$REPO_ROOT"
w=build/probe/gohan-font; mkdir -p "$w"
ttf=build/font/PixelMplus12-Regular.ttf; [[ -f $ttf ]] || { echo "先に scripts/run.sh font を実行する"; exit 1; }
python3 -I - "$w" <<'PY'
import sys
def rows(a, b):
    out = []
    for r in range(a, b + 1):
        for c in range(1, 95):
            try: out.append(bytes([0xA0 + r, 0xA0 + c]).decode("euc_jp"))
            except UnicodeDecodeError: pass
    return out
k = [c for c in rows(1, 8) if not c.isspace()]
for n, last in (("l1", 47), ("l2", 84)):
    s = k + rows(16, last); print(n, "chars wanted:", len(s))
    open(f"{sys.argv[1]}/{n}.chars", "w", encoding="utf-8").write("".join(s))
PY
conv() {
  docker run --rm -u "$(id -u):$(id -g)" -e HOME=/tmp -e npm_config_cache=/tmp/npm -e npm_config_update_notifier=false \
    -v "$REPO_ROOT":/w -w /w node:22-alpine npx -y lv_font_conv@1.5.3 --no-compress --bpp 1 --size 12 --font "$ttf" \
    -r 0x20-0x7e --symbols "$(cat "$w/$1.chars")" --format lvgl --lv-font-name "font_$1" -o "$w/$1.c"
  sed -i 's/#include "lvgl\/lvgl.h"/#include "lvgl.h"/' "$w/$1.c"
}
conv l1 & a=$!; conv l2 & b=$!; wait $a; wait $b
in_builder '
for f in src/ui/fonts/kyou_font_12 '"$w"'/l1 '"$w"'/l2; do
  o='"$w"'/$(basename $f).o
  xtensa-esp32-elf-gcc -Os -DLV_CONF_INCLUDE_SIMPLE -DLV_LVGL_H_INCLUDE_SIMPLE -Isrc/ui -Isrc/firmware/managed_components/lvgl__lvgl -c $f.c -o $o
  echo "$(basename $f): glyphs $(grep -c "/\* U+" $f.c), flash $(xtensa-esp32-elf-size -A $o | awk "/rodata|\.data/ {s+=\$2} END {print s}") bytes"
done'
