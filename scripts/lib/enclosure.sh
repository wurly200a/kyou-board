#!/usr/bin/env bash
# 筐体の CAD(build123d)をコンテナで実行するための共通関数。タスクから source して使う(ADR-0030)。
#
#   source "$REPO_ROOT/scripts/lib/enclosure.sh"
#   in_enclosure python -m enclosure build
#
# イメージは .github/workflows/enclosure-image.yml が ghcr に push したもの。タグの正は docker/enclosure/TAG
# (手元と CI で同じタグを使う。手元だけ試すなら .env.local で ENCLOSURE_IMAGE を上書きする)。
# 手元の uid で動かし、作業ディレクトリはリポジトリのルート。ENCLOSURE_DOCKER_OPTS で docker run の引数を足せる
# (enclosure-show は --network host を足して、ホストの OCP CAD Viewer に送る)。

: "${ENCLOSURE_IMAGE:=ghcr.io/wurly200a/kyou-board/enclosure:$(tr -d '[:space:]' < "$REPO_ROOT/docker/enclosure/TAG")}"

in_enclosure() {
  docker run --rm \
    -v "$REPO_ROOT":/work -w /work \
    -u "$(id -u):$(id -g)" \
    -e HOME=/tmp -e PYTHONDONTWRITEBYTECODE=1 \
    ${ENCLOSURE_DOCKER_OPTS:-} \
    "$ENCLOSURE_IMAGE" "$@"
}
