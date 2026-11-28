#!/usr/bin/env bash
# 実機(USB シリアル)を扱うタスクの共通部分。タスクから source して使う(builder.sh の後に)。ADR-0011
#
#   esp_port_resolve   ポートを決め、ESP_PORT(実体のパス)と ESP_DOCKER_OPTS(--device / --group-add)を設定する
#                      ESPPORT(.env.local にも書ける)があればそれ。なければ /dev/serial/by-id/ がちょうど 1 つのときにそれ
#   esp_stop_monitor   モニタ(monitor.daemon)が動いていれば止め、コンテナが消えるまで待つ
#   ESP_BAUD_FLASH     書き込み・読み出しの速度(既定 460800)

: "${ESP_BAUD_FLASH:=460800}"

esp_port_resolve() {
  local p
  if [[ -n "${ESPPORT:-}" ]]; then
    p="$ESPPORT"
    [[ -e "$p" ]] || { echo "ESPPORT=$p がありません(ボードの接続を確認)" >&2; return 1; }
  else
    local ids=(/dev/serial/by-id/*)
    [[ -e "${ids[0]}" ]] || { echo "USB シリアルが見つかりません(/dev/serial/by-id/ が空)。ボードを接続するか ESPPORT を設定してください" >&2; return 1; }
    if (( ${#ids[@]} > 1 )); then
      echo "USB シリアルが複数あります。ESPPORT で指定してください(.env.local に書けます):" >&2
      printf '  %s\n' "${ids[@]}" >&2
      return 1
    fi
    p="${ids[0]}"
  fi
  ESP_PORT="$(readlink -f "$p")"
  ESP_DOCKER_OPTS="--device $ESP_PORT:$ESP_PORT --group-add $(stat -c %g "$ESP_PORT")"
  echo "port: $p -> $ESP_PORT"
}

esp_stop_monitor() {
  [[ -f "$REPO_ROOT/logs/monitor.pid" ]] || return 0
  echo "monitor が動いているので止めます(ポートを空けるため)"
  "$REPO_ROOT/scripts/run.sh" stop monitor || true
  local name="kyou-board-monitor-$(id -u)" i
  for i in $(seq 1 50); do
    docker inspect "$name" >/dev/null 2>&1 || return 0
    sleep 0.1
  done
  docker rm -f "$name" >/dev/null 2>&1 || true
}
