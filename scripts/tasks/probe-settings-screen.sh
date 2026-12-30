#!/usr/bin/env bash
# desc: 初期設定・情報・リセットの画面の案を captures/probe-settings-screen/ に PNG で描く(phase12 Step 0)
set -euo pipefail
source "$REPO_ROOT/scripts/lib/builder.sh"
cd "$REPO_ROOT"
out=captures/probe-settings-screen; w=build/probe/settings-screen; mkdir -p "$out" "$w"
in_host_builder "cmake -S scripts/probe/settings/screen -B $w -G Ninja >$w/build.log && cmake --build $w -j3 >>$w/build.log && $w/settings-screen $out || { grep -m10 -i error $w/build.log; exit 1; }"
ls "$out"
