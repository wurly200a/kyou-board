#!/usr/bin/env bash
# desc: ホスト用の実行ファイルをビルドして実行する(開発機では SDL のウィンドウに画面を出す。「済み」は build/host-state に保存する。引数は kyou-host へ: --seconds N)
set -euo pipefail
source "$REPO_ROOT/scripts/lib/builder.sh"
"$REPO_ROOT/scripts/tasks/build-host.sh"
# 開発機の X(Wayland のセッションでは XWayland)をコンテナに渡す。画面がなければ kyou-host はウィンドウを開かずに終わる
opts=""
if [[ -n "${DISPLAY:-}" && -d /tmp/.X11-unix ]]; then
  # LIBGL_ALWAYS_SOFTWARE: GPU を渡していないので、Mesa が GPU のドライバを探して出す警告を抑える(描画はもともとソフトウェア)
  opts="-e DISPLAY=$DISPLAY -v /tmp/.X11-unix:/tmp/.X11-unix -e LIBGL_ALWAYS_SOFTWARE=1"
  if [[ -n "${XAUTHORITY:-}" && -f "$XAUTHORITY" ]]; then
    opts="$opts -e XAUTHORITY=/tmp/.Xauthority -v $XAUTHORITY:/tmp/.Xauthority:ro"
  fi
fi
BUILDER_DOCKER_OPTS="$opts ${BUILDER_DOCKER_OPTS:-}" in_host_builder "build/host/kyou-host --state-dir build/host-state $*"
