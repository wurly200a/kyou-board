#!/usr/bin/env bash
# desc: 設定画面(Web サーバ・認証)・アクセスポイント・mDNS を足したときの大きさと、NVS の容量・電源断を QEMU で測る(phase12 Step 0)
set -euo pipefail
source "$REPO_ROOT/scripts/lib/builder.sh"
cd "$REPO_ROOT"
b=build/probe/settings; mkdir -p "$b"
# 試作のページに、ブラウザで開いたときだけ動く確認(/#selftest。ログイン → 保存 → 読み直し)を足す
{ cat scripts/probe/m3-mock/settings.html; cat scripts/probe/settings/selftest.html; } | gzip -9nc >"$b/page.html.gz"
for l in 0 1 2; do mkdir -p "$b/src$l"; cp -r scripts/probe/settings/fw/. "$b/src$l/"; cp src/firmware/partitions.csv "$b/src$l/"; done
printf 'dependencies:\n  espressif/mdns: "*"\n' >"$b/src2/main/idf_component.yml"
in_builder 'set -e
b='"$b"'
build() {
  local l=$1
  idf.py -C $b/src$l -B $PWD/$b/l$l -D SDKCONFIG=$PWD/$b/l$l/sdkconfig -D PROBE_LEVEL=$l -D PROBE_PAGE=$PWD/$b/page.html.gz reconfigure >$b/l$l.log 2>&1 && ninja -C $b/l$l -j3 >>$b/l$l.log 2>&1 || { echo "build $l failed"; grep -m8 -i "error" $b/l$l.log; return 1; }
  (cd $b/l$l && python -m esptool --chip esp32 merge_bin --fill-flash-size 4MB -o flash.bin @flash_args >/dev/null)
  echo "size level $l: $(stat -c %s $b/l$l/probe-settings.bin)"
}
build 0 & p0=$!; build 1 & p1=$!; build 2 & p2=$!
rc=0; for p in $p0 $p1 $p2; do wait $p || rc=1; done; [ $rc = 0 ] || exit 1
echo "page: $(stat -c %s $b/page.html.gz) bytes gzip"
grep -A2 "espressif/mdns" $b/src2/dependencies.lock | head -8
python3 -I scripts/probe/settings/drive.py $b
grep -a "probe: heap" $b/web.log | head -3
'
