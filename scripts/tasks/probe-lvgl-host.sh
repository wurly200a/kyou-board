#!/usr/bin/env bash
# desc: LVGL v9 をホスト(ビルダー内、SDL なし)でビルドし、128x64 1bit の画面を PNG に 2 回出して同一か比べる(phase03 Step 0)
set -euo pipefail
source "$REPO_ROOT/scripts/lib/builder.sh"
out=captures/probe-lvgl-host; mkdir -p "$out"
in_builder '
set -e
b=build/probe/lvgl-host
s=$(date +%s); cmake -S scripts/probe/lvgl-host -B $b -G Ninja -DCMAKE_BUILD_TYPE=Release >/dev/null; m=$(date +%s)
cmake --build $b 2>&1 | tail -2; e=$(date +%s)
echo "configure(fetch)=$((m-s))s build=$((e-m))s"
$b/probe_lvgl '"$out"'/screen-1.png; $b/probe_lvgl '"$out"'/screen-2.png
'
sha256sum "$out"/screen-*.png
cmp "$out"/screen-1.png "$out"/screen-2.png && echo "deterministic: same bytes"
du -sh build/probe/lvgl-host/_deps/lvgl-src | cut -f1 | sed 's/^/lvgl source: /'
