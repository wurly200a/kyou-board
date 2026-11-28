#!/usr/bin/env bash
# desc: QEMU でファームウェアを動かし続ける(停止: scripts/run.sh stop sim)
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

BUILDER_DOCKER_OPTS="--name $name ${BUILDER_DOCKER_OPTS:-}" in_builder "$QEMU_RUN" &
wait $!
