#!/usr/bin/env bash
# KiCad(kicad-cli)をコンテナで実行するための共通関数。タスクから source して使う(ADR-0016)。
#
#   source "$REPO_ROOT/scripts/lib/kicad.sh"
#   in_kicad kicad-cli sch erc ...
#
# 手元の uid で動かし、HOME はコンテナの中の書ける場所にする。CI のランナー(uid 1001)でも手元でも同じ動きになる。
# ライブラリはプロジェクトの sym-lib-table(docs/hw/kicad/)だけを使う(イメージのユーザーの設定に頼らない)。
# イメージを変える場合は、この既定値を変える(手元だけ試すなら .env.local で上書きする)。

: "${KICAD_IMAGE:=kicad/kicad:10.0.8}"
: "${KICAD_WORKDIR:=/project}"
# 回路図のプロジェクト(リポジトリのルートからの相対)
: "${KICAD_PROJECT_DIR:=docs/hw/kicad}"
KICAD_SCH="$KICAD_PROJECT_DIR/kyou-board.kicad_sch"

in_kicad() {
  docker run --rm \
    -v "$REPO_ROOT":"$KICAD_WORKDIR" \
    -w "$KICAD_WORKDIR" \
    -u "$(id -u):$(id -g)" \
    -e HOME=/tmp/home \
    -e PYTHONDONTWRITEBYTECODE=1 \
    --entrypoint bash \
    "$KICAD_IMAGE" \
    -c "mkdir -p /tmp/home && $*"
}
