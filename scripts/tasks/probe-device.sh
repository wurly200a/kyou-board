#!/usr/bin/env bash
# desc: 実機の確認用ファームウェア(phase11c Step 3。引数: build <hang|meals> / flash <hang|meals>。製品のソースは変えない。アプリの領域だけを書く。書き込みは人の許可を得てから)
#   hang  = UART のコマンドで固まらせる・接続先を切り替える(scripts/probe/hang/device.py)
#   meals = 架空の時計と予定(scripts/probe/fake-meals/)
set -euo pipefail
source "$REPO_ROOT/scripts/lib/builder.sh"
source "$REPO_ROOT/scripts/lib/esp_port.sh"
cmd="${1:-}" kind="${2:-}"
[[ "$cmd" =~ ^(build|flash)$ && "$kind" =~ ^(hang|meals)$ ]] || { echo "引数: build|flash hang|meals" >&2; exit 1; }
b="build/probe/device-$kind"
if [[ "$cmd" == build ]]; then
  [[ -f "$REPO_ROOT/build/secrets/gohan_credentials.h" ]] || { echo "先に scripts/run.sh build を実行してください" >&2; exit 1; }
  mkdir -p "$REPO_ROOT/$b"
  rsync -a --delete "$REPO_ROOT/src/" "$REPO_ROOT/$b/src/"
  cp "$REPO_ROOT/VERSION" "$REPO_ROOT/$b/VERSION"
  case "$kind" in
    hang) python3 -I "$REPO_ROOT/scripts/probe/hang/device.py" "$REPO_ROOT/$b/src" ;;
    meals) patch -s -p1 -d "$REPO_ROOT/$b" <"$REPO_ROOT/scripts/probe/fake-meals/fake-meals.patch" ;;
  esac
  in_builder "idf.py -C $b/src/firmware -B \$PWD/$b/fw -D SDKCONFIG=\$PWD/$b/fw/sdkconfig -D KYOU_SECRETS_DIR=\$PWD/build/secrets build"
else
  esp_port_resolve; esp_stop_monitor
  BUILDER_DOCKER_OPTS="$ESP_DOCKER_OPTS ${BUILDER_DOCKER_OPTS:-}" \
    in_builder "python -m esptool --chip esp32 -p $ESP_PORT -b $ESP_BAUD_FLASH write_flash 0x10000 $b/fw/kyou-board.bin"
fi
