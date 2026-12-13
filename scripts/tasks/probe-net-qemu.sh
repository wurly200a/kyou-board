#!/usr/bin/env bash
# desc: QEMU の open_eth で DHCP と NTP が通るか、Wi-Fi と open_eth を入れたときのサイズを測る(phase07 Step 0)
#   (a) 外の NTP(pool.ntp.org、ntp.nict.jp)  (b) コンテナの中の SNTP サーバ(QEMU から 10.0.2.2)  (c) サイズ(ネットワークなしと比べる)
set -euo pipefail
source "$REPO_ROOT/scripts/lib/builder.sh"
out=captures/probe-net-qemu; mkdir -p "$out"; rm -f "$out"/*
# (b) で、一般のユーザーのまま UDP 123 を開けるようにする(コンテナの中だけの設定)
BUILDER_DOCKER_OPTS="--sysctl net.ipv4.ip_unprivileged_port_start=0" in_builder '
set -e
p=scripts/probe/net-qemu; b=$PWD/build/probe/net-qemu; c=$PWD/'"$out"'
build() {  # $1 = 名前、残り = idf.py の -D
  local name=$1; shift
  local s=$(date +%s)
  idf.py -C $p -B $b -D SDKCONFIG=$b/sdkconfig "$@" build >$c/build-$name.log 2>&1 || { tail -30 $c/build-$name.log; exit 1; }
  echo "build $name: $(( $(date +%s) - s ))s, app $(stat -c %s $b/probe-net-qemu.bin) bytes"
  (cd $b && python -m esptool --chip esp32 merge_bin --fill-flash-size 4MB -o $c/flash-$name.bin @flash_args >/dev/null)
}
run() {  # $1 = 名前
  timeout 60 qemu-system-xtensa -machine esp32 -display none -nic user,model=open_eth \
    -drive file=$c/flash-$1.bin,if=mtd,format=raw -serial mon:stdio </dev/null >$c/qemu-$1.log 2>&1 &
  local pid=$!
  for i in $(seq 1 60); do grep -qE "probe: (done|no ip|sntp timeout)" $c/qemu-$1.log 2>/dev/null && break; sleep 1; done
  kill $pid 2>/dev/null; wait $pid 2>/dev/null || true
  grep "probe:" $c/qemu-$1.log | tr -d "\r" || echo "(no probe lines)"
}
echo "--- (c) size"
build minimal -D PROBE_MINIMAL=1 -D PROBE_NTP_SERVER=pool.ntp.org
build pool -D PROBE_MINIMAL=0 -D PROBE_NTP_SERVER=pool.ntp.org
idf.py -C $p -B $b size 2>/dev/null | grep -E "Total image size|Used static|Flash Code|Flash Data" || true
build nict -D PROBE_MINIMAL=0 -D PROBE_NTP_SERVER=ntp.nict.jp
build local -D PROBE_MINIMAL=0 -D PROBE_NTP_SERVER=10.0.2.2
echo "--- (a) open_eth + pool.ntp.org (3 runs)"
for i in 1 2 3; do run pool | grep -E "synced|timeout|no ip"; done
echo "--- (a2) open_eth + ntp.nict.jp (3 runs)"
for i in 1 2 3; do run nict | grep -E "synced|timeout|no ip"; done
echo "--- (b) open_eth + SNTP server in the container (10.0.2.2)"
python3 -I $p/sntp_server.py >$c/sntp-server.log 2>&1 &
spid=$!
sleep 1
run local
kill $spid 2>/dev/null || true
cat $c/sntp-server.log
echo "--- container clock (UTC): $(date -u "+%Y-%m-%d %H:%M:%S")"
'
