#!/usr/bin/env bash
# desc: QEMU の UART0 に行を送り込み、ファームウェアが読めるかを確かめる(phase05 Step 0。ADR-0005)
# 送り方 2 つ: (a) -serial mon:stdio に標準入力から流す(今の sim-test の形)
#              (b) -chardev socket(unix)+ logfile。ソケットに書き、出力はファイルで読む
set -euo pipefail
source "$REPO_ROOT/scripts/lib/builder.sh"
out=captures/probe-uart-qemu; mkdir -p "$out"; rm -f "$out"/*
in_builder '
set -e
b=$PWD/build/probe/uart-qemu; c=$PWD/'"$out"'
s=$(date +%s)
idf.py -C scripts/probe/uart-qemu -B $b -D SDKCONFIG=$b/sdkconfig build >$c/build.log 2>&1 || { tail -30 $c/build.log; exit 1; }
echo "build: $(( $(date +%s) - s ))s"
cd $b && python -m esptool --chip esp32 merge_bin --fill-flash-size 4MB -o qemu_flash.bin @flash_args >/dev/null
q="qemu-system-xtensa -machine esp32 -display none -drive file=qemu_flash.bin,if=mtd,format=raw"
echo "--- (a) mon:stdio, stdin"
( for i in $(seq 1 20); do grep -q "probe: ready" $c/a.log 2>/dev/null && break; sleep 1; done
  printf "btn press\n"; sleep 0.3; printf "btn release\n"; sleep 2 ) | timeout 40 $q -serial mon:stdio >$c/a.log 2>&1 || true
grep "probe:" $c/a.log || echo "(no probe lines)"
echo "--- (b) chardev socket + logfile"
sock=/tmp/probe-uart.sock; rm -f $sock
timeout 40 $q -chardev socket,id=s0,path=$sock,server=on,wait=off,logfile=$c/b.log -serial chardev:s0 -monitor none >$c/b.err 2>&1 &
pid=$!
for i in $(seq 1 20); do grep -q "probe: ready" $c/b.log 2>/dev/null && break; sleep 1; done
python3 -I -c "
import socket,sys,time
s=socket.socket(socket.AF_UNIX); s.connect(sys.argv[1])
s.sendall(b\"btn press\n\"); time.sleep(0.3); s.sendall(b\"btn release\n\"); time.sleep(2)
" $sock
kill $pid 2>/dev/null; wait $pid 2>/dev/null || true
grep "probe:" $c/b.log || { echo "(no probe lines)"; head -5 $c/b.err; }
'
