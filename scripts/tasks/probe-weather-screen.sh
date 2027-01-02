#!/usr/bin/env bash
# desc: 天気の画面と、QR コードでログインする画面の案を captures/probe-weather-screen/ に PNG で描く(phase14 Step 0)
set -euo pipefail
source "$REPO_ROOT/scripts/lib/builder.sh"
cd "$REPO_ROOT"
out=captures/probe-weather-screen; w=build/probe/weather-screen; mkdir -p "$out" "$w"
in_host_builder "cmake -S scripts/probe/weather/screen -B $w -G Ninja >$w/build.log && cmake --build $w -j4 >>$w/build.log && $w/weather-screen $out || { grep -m10 -i error $w/build.log; exit 1; }"
ls "$out"
