#!/usr/bin/env bash
# desc: IDF の hello_world を使い捨てコンテナでビルドし QEMU で起動できるか確かめる(phase01 Step 0)
set -uo pipefail
source "$REPO_ROOT/scripts/lib/builder.sh"

docker run --rm --entrypoint bash "$BUILDER_IMAGE" -lc '
set -e
export IDF_PATH=/opt/esp-idf IDF_TOOLS_PATH=/opt/espressif
apt-get update -qq >/dev/null 2>&1 && apt-get install -y -qq libsdl2-2.0-0 libslirp0 >/dev/null 2>&1
python3 "$IDF_PATH/tools/idf_tools.py" install qemu-xtensa 2>&1 | tail -1
. "$IDF_PATH/export.sh" >/dev/null 2>&1
cp -r "$IDF_PATH/examples/get-started/hello_world" /tmp/hw && cd /tmp/hw
idf.py set-target esp32 >/dev/null 2>&1
start=$(date +%s); idf.py build >/tmp/build.log 2>&1 || { tail -30 /tmp/build.log; exit 1; }
echo "build: ok ($(( $(date +%s) - start ))s), $(ls -l build/hello_world.bin | awk "{print \$5}") bytes"
(cd build && python -m esptool --chip esp32 merge_bin --fill-flash-size 4MB -o ../qemu_flash.bin @flash_args) > /tmp/merge.log 2>&1 || { cat /tmp/merge.log; exit 1; }
ls -l qemu_flash.bin
q=$(command -v qemu-system-xtensa || ls "$IDF_TOOLS_PATH"/tools/qemu-xtensa/*/qemu/bin/qemu-system-xtensa | head -1)
timeout 30 "$q" -nographic -machine esp32 -drive file=qemu_flash.bin,if=mtd,format=raw > /tmp/qemu.log 2>&1 &
pid=$!
for i in $(seq 1 30); do grep -q "Hello world!" /tmp/qemu.log && break; sleep 1; done
kill $pid 2>/dev/null || true
grep -E "ESP-IDF|Hello world|This is esp32" /tmp/qemu.log | head -5
grep -q "Hello world!" /tmp/qemu.log && echo "qemu smoke: PASS (${i}s)" || { echo "qemu smoke: FAIL"; tail -20 /tmp/qemu.log; exit 1; }
'
