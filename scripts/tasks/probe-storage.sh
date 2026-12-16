#!/usr/bin/env bash
# desc: 保存の形式(NVS、LittleFS + JSON)を QEMU で比べる。アプリの大きさ、スタック、起動し直したときの復元、壊れた領域での起動(phase09 Step 0)
set -uo pipefail
source "$REPO_ROOT/scripts/lib/builder.sh"
source "$REPO_ROOT/scripts/lib/qemu.sh"
out=captures/probe-storage; mkdir -p "$out"
for kind in ${*:-base nvs littlefs}; do
  w=build/probe-storage/$kind
  rm -rf "$w/src"; mkdir -p "$w"
  cp -r src VERSION "$w/"
  python3 -I scripts/probe/storage/apply.py "$w" "$kind" || exit 1
  # Wi-Fi の認証情報は渡さない(空の値のヘッダになる)
  in_builder "idf.py -C $w/src/firmware -B \$PWD/$w/build -D SDKCONFIG=\$PWD/$w/build/sdkconfig build" >"$out/$kind-build.log" 2>&1 ||
    { echo "[$kind] build: FAIL"; tail -30 "$out/$kind-build.log"; exit 1; }
  echo "[$kind] app size: $(stat -c %s "$w/build/kyou-board.bin")"
  BUILDER_DOCKER_OPTS="$QEMU_DOCKER_OPTS" in_builder "$SNTP_SERVER_RUN_FIXED
cd $w/build && python -m esptool --chip esp32 merge_bin --fill-flash-size 4MB -o qemu_flash.bin @flash_args >/dev/null && cd - >/dev/null &&
python3 -I scripts/probe/storage/drive.py $w/build/qemu_flash.bin $kind $out"
done
