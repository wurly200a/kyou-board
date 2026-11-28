#!/usr/bin/env bash
# desc: uid が 1000 以外(CI のランナーを想定)でも IDF のビルドと QEMU が動くか確かめる(phase01a Step 0)
#   引数: uid(既定 1001)。mode A = in_builder と同じ -u 起動 / mode B = -u なし(entrypoint が HOST_UID に合わせる)
set -uo pipefail
source "$REPO_ROOT/scripts/lib/builder.sh"
uid="${1:-1001}"

script='set -e
. "$IDF_PATH/export.sh" >/dev/null 2>&1
echo "id: $(id)  HOME=$HOME"
w=$(mktemp -d); cp -r "$IDF_PATH/examples/get-started/hello_world" "$w/hw"; cd "$w/hw"
idf.py set-target esp32 >/dev/null 2>&1
idf.py build >"$w/build.log" 2>&1 && echo "build: ok" || { echo "build: FAIL"; tail -20 "$w/build.log"; exit 1; }
(cd build && python -m esptool --chip esp32 merge_bin --fill-flash-size 4MB -o ../flash.bin @flash_args >/dev/null)
timeout 20 qemu-system-xtensa -nographic -machine esp32 -drive file=flash.bin,if=mtd,format=raw >"$w/q.log" 2>&1 || true
grep -q "Hello world!" "$w/q.log" && echo "qemu: PASS" || { echo "qemu: FAIL"; tail -10 "$w/q.log"; exit 1; }'

rc=0
echo "== mode A: -u $uid:$uid, HOME=/tmp (same as in_builder)"
docker run --rm -u "$uid:$uid" -e HOME=/tmp "$BUILDER_IMAGE" bash -lc "$script" || rc=1
echo "== mode B: no -u, HOST_UID=$uid (entrypoint + gosu)"
docker run --rm -e HOST_UID="$uid" -e HOST_GID="$uid" "$BUILDER_IMAGE" bash -lc "$script" || rc=1
exit $rc
