#!/usr/bin/env bash
# desc: 実機のフラッシュを読み出して保存する(引数: サイズ、既定 0x800000。保存先 CAPTURE_DIR。読み取りのみ)
set -uo pipefail
source "$REPO_ROOT/scripts/lib/builder.sh"
source "$REPO_ROOT/scripts/lib/esp_port.sh"

size="${1:-0x800000}"
esp_port_resolve || exit 1
esp_stop_monitor
mkdir -p "$CAPTURE_DIR"
rel="${CAPTURE_DIR#"$REPO_ROOT"/}"
[[ "$rel" != /* ]] || { echo "CAPTURE_DIR はリポジトリの中にしてください: $CAPTURE_DIR" >&2; exit 1; }
out="$rel/flash-$(date +%Y%m%d-%H%M%S).bin"
BUILDER_DOCKER_OPTS="$ESP_DOCKER_OPTS ${BUILDER_DOCKER_OPTS:-}" \
  in_builder "python -m esptool --chip esp32 -p $ESP_PORT -b $ESP_BAUD_FLASH read_flash 0 $size $out" || exit 1
ls -l "$REPO_ROOT/$out"
sha256sum "$REPO_ROOT/$out"
