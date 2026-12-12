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

# コミットする回路図の画像(設計書から参照する。ADR-0017)と、回路図から作る表を持つガイド
KICAD_DOC_SVG=docs/images/schematic/kyou-board.svg
KICAD_WIRING_GUIDE=docs/guide/assemble.md
# ブレッドボードの配置(配置の正)と、そこから作る図(ADR-0019)
KICAD_BREADBOARD=docs/hw/breadboard.toml
KICAD_BREADBOARD_SVG=docs/images/breadboard/kyou-board.svg

# kicad_render <回路図> <出力先>: PDF・SVG(図面の枠つき)・ネットリストと、設計書用の SVG(<名前>.doc.svg)を出す。
# 設計書用の SVG は、図面の枠と背景なしで出し、絵のある範囲に切り詰め、日時を消したもの(同じ回路図からは同じバイト列)
kicad_render() {
  local sch=$1 out=$2 name
  name="$(basename "$sch" .kicad_sch)"
  rm -rf "$out" && mkdir -p "$out/doc-raw"
  in_kicad "kicad-cli sch export pdf -o $out/$name.pdf '$sch' >/dev/null \
    && kicad-cli sch export svg -o $out '$sch' >/dev/null \
    && kicad-cli sch export svg --exclude-drawing-sheet --no-background-color -o $out/doc-raw '$sch' >/dev/null \
    && kicad-cli sch export netlist -o $out/$name.net '$sch' >/dev/null \
    && python3 -I scripts/lib/svg_crop.py $out/doc-raw/$name.svg $out/$name.doc.svg"
}
