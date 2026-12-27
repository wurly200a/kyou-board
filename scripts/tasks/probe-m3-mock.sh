#!/usr/bin/env bash
# desc: M3 の画面とボタン操作の試作(scripts/probe/m3-mock/)。引数なしでウィンドウ、png で全画面を captures/probe-m3-mock/ に書く
set -euo pipefail
source "$REPO_ROOT/scripts/lib/builder.sh"
cd "$REPO_ROOT"
w=build/probe/m3-mock; out=captures/probe-m3-mock
mkdir -p "$w" "$out"
# 試作用のフォント: 使う字だけを作る(作り方は scripts/tasks/font.sh と同じ。リポジトリには入れない)
python3 -I - scripts/probe/m3-mock/main.cpp "$w/chars.txt" <<'PY'
import re, sys
s = re.sub(r"//[^\n]*", "", open(sys.argv[1], encoding="utf-8").read())
open(sys.argv[2], "w", encoding="utf-8").write("".join(sorted({c for c in s if ord(c) > 0x7E and not c.isspace()})))
PY
if [[ ! -f "$w/font.c" || "$w/chars.txt" -nt "$w/font.c" ]]; then
  [[ -f "$w/pm.zip" ]] || curl -fsSL -o "$w/pm.zip" https://github.com/itouhiro/PixelMplus/releases/download/v1.0.0/PixelMplus-20130602.zip
  echo "ca4b5eecc9cf869e85d480000084ecc0fb24c16fc8b37b4046145ecd642fae11  $w/pm.zip" | sha256sum -c --quiet -
  python3 -I -c 'import sys,zipfile; open(sys.argv[2],"wb").write(zipfile.ZipFile(sys.argv[1]).read("PixelMplus-20130602/PixelMplus12-Regular.ttf"))' "$w/pm.zip" "$w/pm12.ttf"
  docker run --rm -u "$(id -u):$(id -g)" -e HOME=/tmp -e npm_config_cache=/tmp/npm -e npm_config_update_notifier=false \
    -v "$REPO_ROOT":/w -w /w node:22-alpine \
    npx -y lv_font_conv@1.5.3 --no-compress --bpp 1 --size 12 --font "$w/pm12.ttf" -r 0x20-0x7e \
    --symbols "$(cat "$w/chars.txt")" --format lvgl --lv-font-name mock_font_12 -o "$w/font.c"
fi
in_host_builder "cmake -S scripts/probe/m3-mock -B $w/cmake -G Ninja -DFONT_C=\$PWD/$w/font.c >/dev/null && cmake --build $w/cmake >$w/build.log || { grep -m20 -E 'error' $w/build.log; exit 1; }"
if [[ "${1:-}" == png ]]; then
  in_host_builder "$w/cmake/m3-mock --png $out"
  exit 0
fi
if [[ -z "${DISPLAY:-}" ]]; then
  echo "m3-mock: DISPLAY がないのでウィンドウを出せません。デスクトップ(RDP など)の端末から実行してください"
  exit 1
fi
opts=""
if [[ -n "${DISPLAY:-}" && -d /tmp/.X11-unix ]]; then
  opts="-e DISPLAY=$DISPLAY -v /tmp/.X11-unix:/tmp/.X11-unix -e LIBGL_ALWAYS_SOFTWARE=1"
  if [[ -n "${XAUTHORITY:-}" && -f "$XAUTHORITY" ]]; then
    opts="$opts -e XAUTHORITY=/tmp/.Xauthority -v $XAUTHORITY:/tmp/.Xauthority:ro"
  fi
fi
BUILDER_DOCKER_OPTS="$opts" in_host_builder "$w/cmake/m3-mock"
