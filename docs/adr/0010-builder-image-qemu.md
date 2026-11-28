---
id: ADR-0010
title: ビルダーイメージに QEMU と GoogleTest を入れる(派生イメージ esp-idf-v5.5-qemu)
status: accepted
date: 2026-11-28
reqs: [REQ-101, REQ-102, REQ-105, REQ-109]
supersedes:
---

## 背景

ADR-0001 で決めたビルダーイメージ `ghcr.io/wurly200a/builder-esp32/esp-idf-v5.5` には、QEMU(`qemu-system-xtensa`)と
GoogleTest が入っていなかった。idf_tools で QEMU を入れようとしても、実行時ライブラリ(libSDL2、libslirp)が無いため失敗する。
`in_builder` は非 root で起動し、イメージに sudo も無いので、タスクの実行時に apt で補うこともできない
(調査: `docs/results/phase01.md`「Step 0 の結果」)。

## 選択肢

1. builder-esp32(別リポジトリ、所有者は同じ人)のイメージを拡張する — 手元・CI が同じイメージのまま / 別リポジトリの変更が要る
2. このリポジトリに派生イメージの Dockerfile を置き、タスクで `docker build` する — リポジトリ内で完結 / CI で毎回ビルドかキャッシュが要る
3. タスクの実行時に導入する — root が要り、毎回の時間もかかる

## 決定

1 を採る。builder-esp32 に派生ステージ `esp-idf-v5.5-qemu`(`FROM esp-idf-v5.5`)を追加し、
`libsdl2-2.0-0`、`libslirp0`、`libgtest-dev` と idf_tools の `qemu-xtensa` を入れる。
既存の `esp-idf-v5.5:5.5.5` は「公開済みのパッチ版は作り直さない」運用のため、別名のイメージにした。

`BUILDER_IMAGE` は `ghcr.io/wurly200a/builder-esp32/esp-idf-v5.5-qemu:5.5.5`(タグで固定)。
既定値は `scripts/lib/builder.sh` と `.github/workflows/ci.yml` の 2 か所。

## 理由と影響

- 増分は展開後で約 94MB(元のイメージは約 16GB)で、あり版・なし版に分ける必要は小さいが、上の運用上の理由で別名になった
- 既存の `esp-idf-v5.5` とはレイヤーを共有しないため、手元では約 16GB を別に取得する
- ESP-IDF のパッチ版を上げるときは、builder-esp32 の `esp-idf-versions.json` の `esp-idf-v5.5-qemu` に版を足して公開し、`BUILDER_IMAGE` の 2 か所を変える
- phase03 で SDL2 の開発用パッケージ(ホストの SDL ウィンドウ用)が必要になったら、同じイメージに足す(新しいタグ)
- ADR-0001 の「ビルダーコンテナを手元と CI で共用する」はそのまま。イメージ名だけをこの ADR で具体化する
