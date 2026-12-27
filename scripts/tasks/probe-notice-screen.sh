#!/usr/bin/env bash
# desc: 知らせの帯と「済み」のあとの画面の案を captures/probe-notice-screen/ に PNG で描く(phase11a Step 0。先に probe-gohan-font を実行する)
set -euo pipefail
source "$REPO_ROOT/scripts/lib/builder.sh"
cd "$REPO_ROOT"
out=captures/probe-notice-screen; w=build/probe/notice-screen; mkdir -p "$out" "$w"
in_host_builder "cmake -S scripts/probe/notice-screen -B $w -G Ninja -DFONT_C=\$PWD/build/probe/gohan-font/l1.c >/dev/null && cmake --build $w >$w/build.log && $w/notice-screen $out || { grep -m10 error $w/build.log; exit 1; }"
ls "$out"
