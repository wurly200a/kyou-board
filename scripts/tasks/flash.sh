#!/usr/bin/env bash
# desc: ファームウェアを実機に書き込む(build/firmware を使う。再ビルドしない。モニタは止める)
set -uo pipefail
source "$REPO_ROOT/scripts/lib/builder.sh"
source "$REPO_ROOT/scripts/lib/esp_port.sh"

[[ -f "$REPO_ROOT/build/firmware/flash_args" ]] || {
  echo "build/firmware がありません。先に scripts/run.sh build を実行してください" >&2; exit 1; }
esp_port_resolve || exit 1
esp_stop_monitor
BUILDER_DOCKER_OPTS="$ESP_DOCKER_OPTS ${BUILDER_DOCKER_OPTS:-}" \
  in_builder "cd build/firmware && python -m esptool --chip esp32 -p $ESP_PORT -b $ESP_BAUD_FLASH write_flash @flash_args"
rc=$?
[[ $rc -eq 0 ]] && echo "flash: done(ログを見るには scripts/run.sh monitor)"
exit $rc
