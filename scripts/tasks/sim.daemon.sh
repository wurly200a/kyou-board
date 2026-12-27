#!/usr/bin/env bash
# desc: QEMU でファームウェアを動かし続ける(開発機では仮想パネルのウィンドウも出す。停止: scripts/run.sh stop sim)
set -uo pipefail
source "$REPO_ROOT/scripts/lib/builder.sh"
source "$REPO_ROOT/scripts/lib/qemu.sh"

qemu_prepare || exit 1
name="kyou-board-sim-$(id -u)"
docker rm -f "$name" >/dev/null 2>&1 || true
# run.sh stop は このスクリプトの bash を kill するだけなので、コンテナは trap で消す
cleanup() { docker rm -f "$name" >/dev/null 2>&1; echo "sim: stopped"; }
trap 'trap - EXIT; cleanup; exit 143' TERM INT
trap cleanup EXIT

# 開発機では仮想パネルをウィンドウに出す(X の受け渡しは run-host と同じ)。画面がなければ offscreen のまま
opts="--name $name"
if [[ -n "${DISPLAY:-}" && -d /tmp/.X11-unix ]]; then
  opts="$opts -e SDL_VIDEODRIVER=x11 -e LIBGL_ALWAYS_SOFTWARE=1 -e DISPLAY=$DISPLAY -v /tmp/.X11-unix:/tmp/.X11-unix"
  if [[ -n "${XAUTHORITY:-}" && -f "$XAUTHORITY" ]]; then
    opts="$opts -e XAUTHORITY=/tmp/.Xauthority -v $XAUTHORITY:/tmp/.Xauthority:ro"
  fi
fi
# 時刻は、コンテナの中の SNTP サーバで合わせる(phase07)。go-han の予定は模擬サーバから取る(phase11b)
BUILDER_DOCKER_OPTS="$opts $QEMU_DOCKER_OPTS ${BUILDER_DOCKER_OPTS:-}" in_builder "$SNTP_SERVER_RUN $GOHAN_MOCK_RUN $QEMU_RUN" &
wait $!
