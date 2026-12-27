#!/usr/bin/env bash
# desc: go-han の取得(HTTPS・JSON)と phase12 の Web サーバを足したときの大きさと、TLS の間のヒープを QEMU で測る(phase11 Step 0)
#   GOHAN_URL と DEVICE_TOKEN があれば、QEMU から実サーバにもつなぐ(読み取りだけ。値は build/ の中のヘッダ(権限 600)に置き、表示しない)
set -euo pipefail
source "$REPO_ROOT/scripts/lib/builder.sh"
cd "$REPO_ROOT"
b=build/probe/gohan; umask 077; mkdir -p "$b/mock" "$b/live"
openssl req -x509 -newkey rsa:2048 -nodes -days 30 -subj /CN=mock.test -addext subjectAltName=DNS:mock.test \
  -keyout "$b/key.pem" -out "$b/cert.pem" 2>/dev/null
python3 -I - "$b" <<'PY'
import datetime, os, sys
b = sys.argv[1]
def c(s): return '"' + "".join(f"\\{x:03o}" for x in s.encode()) + '"'
def put(d, url, token, ca, date):
    p = f"{b}/{d}/probe_target.h"
    text = f"#define PROBE_URL {c(url)}\n#define PROBE_TOKEN {c(token)}\n#define PROBE_CA {c(ca)}\n#define PROBE_DATE {c(date)}\n"
    with open(os.open(p, os.O_WRONLY | os.O_CREAT | os.O_TRUNC, 0o600), "w") as f: f.write(text)
put("mock", "https://10.0.2.2:8443", "mock-token", open(f"{b}/cert.pem").read(), "2026-12-27")
url = os.environ.get("GOHAN_URL", "").rstrip("/")
if url.startswith("https://"):
    put("live", url, os.environ["DEVICE_TOKEN"], "", datetime.date.today().isoformat())
elif os.path.exists(f"{b}/live/probe_target.h"): os.remove(f"{b}/live/probe_target.h")
PY
in_builder '
b='"$b"'
build() {  # $1 = 名前、残り = -D。4 つを並べるので、1 つあたり 2 ジョブに抑える
  local n=$1; shift
  idf.py -C scripts/probe/gohan/fw -B $PWD/$b/$n -D SDKCONFIG=$PWD/$b/$n/sdkconfig "$@" reconfigure >$b/$n.log 2>&1 && ninja -C $b/$n -j2 >>$b/$n.log 2>&1 || { echo "build $n failed"; grep -m5 "error" $b/$n.log; return 1; }
  (cd $b/$n && python -m esptool --chip esp32 merge_bin --fill-flash-size 4MB -o flash.bin @flash_args >/dev/null)
  echo "size $n: $(stat -c %s $b/$n/probe-gohan.bin)"
}
D=$PWD/scripts/probe/gohan/fw/sdkconfig.defaults; T=$PWD/$b
build base -D PROBE_LEVEL=0 & p1=$!
build https -D PROBE_LEVEL=1 -D PROBE_SECRETS=$T/mock & p2=$!
build https-cmn -D PROBE_LEVEL=1 -D PROBE_SECRETS=$T/$([ -f $b/live/probe_target.h ] && echo live || echo mock) "-DSDKCONFIG_DEFAULTS=$D;$PWD/scripts/probe/gohan/fw/sdkconfig.cmn" & p3=$!
build web -D PROBE_LEVEL=2 -D PROBE_SECRETS=$T/mock & p4=$!
rc=0; for p in $p1 $p2 $p3 $p4; do wait $p || rc=1; done; [ $rc = 0 ] || exit 1
python3 -I scripts/probe/gohan/mock_server.py 8443 mock-token $b/cert.pem $b/key.pem >$b/server.log 2>&1 & srv=$!
run() {
  timeout 90 qemu-system-xtensa -machine esp32 -display none -nic user,model=open_eth -drive file=$b/$1/flash.bin,if=mtd,format=raw \
    -serial mon:stdio </dev/null >$b/$1.qemu.log 2>&1 & local q=$!
  for i in $(seq 1 85); do grep -q "probe: done" $b/$1.qemu.log 2>/dev/null && break; sleep 1; done
  kill $q 2>/dev/null; wait $q 2>/dev/null
  echo "--- run $1"; grep -a "probe:" $b/$1.qemu.log | tr -d "\r"
}
run https & r1=$!; run https-cmn & r2=$!; run web & r3=$!; wait $r1 $r2 $r3; kill $srv
'
