#!/usr/bin/env bash
# desc: 実機のシリアルログを読み続ける(引数: --no-reset。停止: scripts/run.sh stop monitor)
set -uo pipefail
source "$REPO_ROOT/scripts/lib/builder.sh"
source "$REPO_ROOT/scripts/lib/esp_port.sh"

esp_port_resolve || exit 1
name="kyou-board-monitor-$(id -u)"
docker rm -f "$name" >/dev/null 2>&1 || true
# run.sh stop は このスクリプトの bash を kill するだけなので、コンテナは trap で消す(sim.daemon と同じ)
cleanup() { docker rm -f "$name" >/dev/null 2>&1; echo "monitor: stopped"; }
trap 'trap - EXIT; cleanup; exit 143' TERM INT
trap cleanup EXIT

BUILDER_DOCKER_OPTS="--name $name $ESP_DOCKER_OPTS ${BUILDER_DOCKER_OPTS:-}" \
  in_builder "python -u scripts/lib/serial_monitor.py $ESP_PORT $*" &
wait $!
