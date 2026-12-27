#!/usr/bin/env bash
# desc: go-han の画面の案を captures/probe-gohan-screen/ に PNG で描く(phase11 Step 0。先に probe-gohan-font を実行する)
set -euo pipefail
source "$REPO_ROOT/scripts/lib/builder.sh"
cd "$REPO_ROOT"
out=captures/probe-gohan-screen; w=build/probe/gohan-screen; mkdir -p "$out" "$w"
in_host_builder "cmake -S scripts/probe/gohan/screen -B $w -G Ninja -DFONT_C=\$PWD/build/probe/gohan-font/l1.c >/dev/null && cmake --build $w >$w/build.log && $w/gohan-screen $out || { grep -m10 error $w/build.log; exit 1; }"
ls "$out"
