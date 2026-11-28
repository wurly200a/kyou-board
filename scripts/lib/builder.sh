#!/usr/bin/env bash
# ビルダーコンテナでコマンドを実行するための共通関数。タスクから source して使う。
#
#   source "$REPO_ROOT/scripts/lib/builder.sh"
#   in_builder idf.py build
#
# 既定のイメージは kybotos / MidiAppBox と同じ系統の ESP-IDF ビルダーの、QEMU・GoogleTest 入りの派生版(ADR-0010)。
# タグで固定する。変更する場合は、この既定値と .github/workflows/ci.yml の env を両方変える
# (手元だけ試すなら .env.local で上書きする)。

: "${BUILDER_IMAGE:=ghcr.io/wurly200a/builder-esp32/esp-idf-v5.5-qemu:5.5.5}"
: "${BUILDER_WORKDIR:=/project}"

in_builder() {
  local tty_opt=()
  [[ -t 0 && -t 1 ]] && tty_opt=(-it)
  docker run --rm "${tty_opt[@]}" \
    -v "$REPO_ROOT":"$BUILDER_WORKDIR" \
    -w "$BUILDER_WORKDIR" \
    -u "$(id -u):$(id -g)" \
    -e HOME=/tmp \
    ${BUILDER_DOCKER_OPTS:-} \
    "$BUILDER_IMAGE" \
    bash -lc "$*"
}
