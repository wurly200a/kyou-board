#!/usr/bin/env bash
# 固まったときの再起動を QEMU で確かめる(REQ-021。phase11c)。sim-test が、ほかの確認と並べて、コンテナの中で動かす。
#   REPO_ROOT=$PWD bash scripts/lib/sim_hang.sh <フラッシュイメージの写し> <ログの置き場所>
# 「済み」にしてから、画面のループを UART の "hang" で固まらせる。見張り(30 秒)が再起動させ、起動し直しても「済み」のままなら成功。
# QEMU は、見張りによる再起動のあと起動に失敗する(phase11c Step 0)。-no-reboot で再起動のところで終わらせ、同じイメージで起動し直す
set -uo pipefail
source "$REPO_ROOT/scripts/lib/qemu.sh"
img=$1 out=$2
fifo=$out/hang.fifo; mkfifo "$fifo"
pid=
trap '[[ -n "$pid" ]] && kill "$pid" 2>/dev/null; rm -f "$fifo"' EXIT
boot() {
  log=$out/$1.log
  eval "exec env ${QEMU_RUN//$QEMU_FLASH_IMG/$img} -no-reboot" <"$fifo" >"$log" 2>&1 &
  pid=$!
  exec 3>"$fifo"
}
wait_for() { # wait_for <文字列>: 30 秒まで
  local i
  for i in $(seq 1 60); do grep -qF "$1" "$log" && return 0; sleep 0.5; done
  echo "sim-hang: FAIL (no '$1')"; exit 1
}
boot hang-1
wait_for 'kyou-board reset: '
wait_for 'kyou-board led: blink'
sleep 2
echo 'btn enter press' >&3
wait_for 'kyou-board reminder: done 2026-12-17'
echo 'hang' >&3
wait_for 'kyou-board uart: hang'
start=$SECONDS
while kill -0 "$pid" 2>/dev/null; do
  (( SECONDS - start < 50 )) || { echo "sim-hang: FAIL (not restarted in 50 s)"; exit 1; }
  sleep 0.5
done
took=$((SECONDS - start))
grep -qE 'task_wdt: +- main' "$log" || { echo "sim-hang: FAIL (stopped, but not by the watchdog)"; exit 1; }
exec 3>&-
boot hang-2
wait_for 'kyou-board storage: restored done 2026-12-17'
echo "sim-hang: PASS (the watchdog restarted a stuck app after ${took}s; done survived)"
