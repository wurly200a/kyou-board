#!/usr/bin/env bash
# desc: 日本語の 1bit フォントを作り(lv_font_conv)、画面の案を PNG に描く(phase08 Step 0。フォントと道具はネットワークから取って試すだけで、リポジトリには入れない)
#   フォント: PixelMplus 10・12(M+ FONT LICENSE)、美咲ゴシック 8(独自の自由なライセンス)。
#   Noto Sans CJK(Alpine の font-noto-cjk)は TTC で lv_font_conv が読めなかった(Unsupported OpenType signature ttcf)
set -euo pipefail
source "$REPO_ROOT/scripts/lib/builder.sh"
w=build/probe/font; dl=$w/dl; out=captures/probe-font
rm -rf "$w/c" "$out"; mkdir -p "$dl" "$w/c" "$out"
# 使う字: 画面の案(main.cpp)の ASCII 以外の字と、ASCII の印字できる字
chars=$(python3 -I -c '
import sys
s=open(sys.argv[1],encoding="utf-8").read()
print("".join(sorted(set(c for c in s if ord(c)>0x7e and c not in "　"))))' scripts/probe/screen-mock/main.cpp)
echo "chars (${#chars}): $chars"
printf '%s' "$chars" > "$w/chars.txt"
docker run --rm -u 0 -v "$REPO_ROOT":/w -w /w node:22-alpine sh -c '
set -e
apk add --no-cache unzip >/dev/null
dl='"$dl"'; c='"$w"'/c
[ -f $dl/pm.zip ] || wget -q -O $dl/pm.zip https://github.com/itouhiro/PixelMplus/releases/download/v1.0.0/PixelMplus-20130602.zip
[ -f $dl/misaki.zip ] || wget -q -O $dl/misaki.zip https://littlelimit.net/arc/misaki/misaki_ttf_2021-05-05.zip
mkdir -p $dl/x && unzip -oq $dl/pm.zip -d $dl/x && unzip -oq $dl/misaki.zip -d $dl/x
find $dl/x -iname "*.ttf" | sort
sym=$(cat '"$w"'/chars.txt)
conv() { # name file size
  npx -y lv_font_conv@1.5.3 --no-compress --bpp 1 --size $3 --font "$2" -r 0x20-0x7e --symbols "$sym" --format lvgl --lv-font-name $1 -o $c/$1.c 2>&1 | tail -2
  echo "$1: $(wc -c < $c/$1.c) bytes of C"
}
conv font_pm12 "$(find $dl/x -name "PixelMplus12-Regular.ttf" | head -1)" 12
conv font_pm10 "$(find $dl/x -name "PixelMplus10-Regular.ttf" | head -1)" 10
conv font_misaki8 "$(find $dl/x -name "misaki_gothic.ttf" | head -1)" 8
chown -R '"$(id -u):$(id -g)"' '"$w"'
'
ls -l "$w/c"
in_host_builder '
set -e
cmake -S scripts/probe/screen-mock -B build/probe/screen-mock -G Ninja -DFONT_DIR=$PWD/'"$w"'/c >/dev/null
cmake --build build/probe/screen-mock 2>&1 | grep -E "error|warning: unused" | head -20 || true
build/probe/screen-mock/screen-mock '"$out"'
# フォントのデータの大きさ(ホストの .o の .rodata。目安)
for f in build/probe/screen-mock/CMakeFiles/screen-mock.dir/*/*/*/*font_*.c.o build/probe/screen-mock/CMakeFiles/screen-mock.dir/**/font_*.c.o; do [ -f "$f" ] && size -A "$f" | awk -v n=$(basename $f) "/rodata/ {s+=\$2} END {print n, s, \"bytes rodata\"}"; done 2>/dev/null | sort -u
'
