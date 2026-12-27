#!/usr/bin/env bash
# desc: 証明書の期限の確認(MBEDTLS_HAVE_TIME_DATE)を有効にし、時計を変えて HTTPS でつながるかを QEMU で見る(phase11b Step 0。先に probe-gohan-fw を実行する)
#   probe-gohan-fw が作った接続先のヘッダを使う。実サーバの分があれば、証明書の一式での動きも見る(読み取りだけ)
set -euo pipefail
source "$REPO_ROOT/scripts/lib/builder.sh"
cd "$REPO_ROOT"
b=build/probe/gohan
[[ -f $b/mock/probe_target.h ]] || { echo "先に scripts/run.sh probe-gohan-fw を実行する"; exit 1; }
now=$(date +%s)
in_builder '
b='"$b"'; now='"$now"'; D=$PWD/scripts/probe/gohan/fw
kinds=mock; [ -f $b/live/probe_target.h ] && kinds="mock live"
build() {
  local n=expiry-$1
  idf.py -C $D -B $PWD/$b/$n -D SDKCONFIG=$PWD/$b/$n/sdkconfig "-DSDKCONFIG_DEFAULTS=$D/sdkconfig.defaults;$D/sdkconfig.expiry" \
    -D PROBE_LEVEL=1 -D PROBE_EXPIRY=$now -D PROBE_SECRETS=$PWD/$b/$1 reconfigure >$b/$n.log 2>&1 && ninja -C $b/$n -j4 >>$b/$n.log 2>&1 ||
    { echo "build $n failed"; grep -m5 "error" $b/$n.log; return 1; }
  (cd $b/$n && python -m esptool --chip esp32 merge_bin --fill-flash-size 4MB -o flash.bin @flash_args >/dev/null)
  echo "size $n: $(stat -c %s $b/$n/probe-gohan.bin)"
}
ps=""; for k in $kinds; do build $k & ps="$ps $!"; done; for p in $ps; do wait $p || exit 1; done
python3 -I scripts/probe/gohan/mock_server.py 8443 mock-token $b/cert.pem $b/key.pem >$b/server.log 2>&1 & srv=$!
run() {
  timeout 90 qemu-system-xtensa -machine esp32 -display none -nic user,model=open_eth -drive file=$b/expiry-$1/flash.bin,if=mtd,format=raw \
    -serial mon:stdio </dev/null >$b/expiry-$1.qemu.log 2>&1 & local q=$!
  for i in $(seq 1 85); do grep -q "probe: done" $b/expiry-$1.qemu.log 2>/dev/null && break; sleep 1; done
  kill $q 2>/dev/null; wait $q 2>/dev/null
  echo "--- run $1"; grep -a "probe: \(clock\|fetch\|done\)" $b/expiry-$1.qemu.log | tr -d "\r"
}
ps=""; for k in $kinds; do run $k & ps="$ps $!"; done; wait $ps; kill $srv
'
