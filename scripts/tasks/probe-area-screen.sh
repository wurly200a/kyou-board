#!/usr/bin/env bash
# desc: ゴミ出しを設定する前・期限の画面の案を captures/probe-area-screen/ に PNG で描く(phase13 Step 0)
set -euo pipefail
source "$REPO_ROOT/scripts/lib/builder.sh"
cd "$REPO_ROOT"
out=captures/probe-area-screen; w=build/probe/area-screen; mkdir -p "$out" "$w"
in_host_builder "cmake -S scripts/probe/area-rules/screen -B $w -G Ninja >$w/build.log && cmake --build $w -j4 >>$w/build.log && $w/area-screen $out || { grep -m10 -i error $w/build.log; exit 1; }"
ls "$out"
