---
id: ADR-0012
title: 設計書の PDF エンジンは Typst(pandoc/typst + Noto CJK)
status: accepted
date: 2026-11-28
reqs: [REQ-108]
supersedes:
---

## 背景

ADR-0008 で PDF 化は pandoc(文書用の別コンテナ)と決め、PDF エンジンは phase02 で決めることにしていた。
phase02 Step 0 で、設計書の全章を 3 方式で実際に変換して比べた(`docs/results/phase02.md`)。

## 選択肢

1. pandoc + LuaLaTeX(luatex-ja)— 組版はきれい / 長いコード行がはみ出す、URL を含む段落で字間が空く、イメージ 1.2GB、変換 24.7s
2. pandoc + WeasyPrint(HTML → PDF)— 折り返しは良い / 見た目を CSS で作り込む必要がある、イメージ 411MB、変換 2.9s
3. pandoc + Typst — 日本語・折り返しが良い、イメージ 394MB、変換 0.7s / 表は既定で中央揃え・両端揃え(数行の設定で直る)

## 決定

pandoc + Typst を使う。イメージは `docker/doc/Dockerfile`(`pandoc/typst:3.14` + Alpine の `font-noto-cjk`)を
タスクの実行時に `docker build` する(ghcr には公開しない。キャッシュなしでも約 6s)。

- 入力は素の Markdown にする。front matter の除去、draft の印、表紙(生成日時・git ハッシュ・REQ 状態集計)は `scripts/tasks/doc.sh` の前処理と pandoc のメタデータで行う
- エンジン固有の書き方は `docker/doc/header.typ`(見た目の調整)だけに置く

## 理由と影響

- 変換が速く、イメージが小さく、日本語の調整がほとんど要らない
- フォントは Noto Sans CJK JP(SIL OFL 1.1。PDF への埋め込み可)
- エンジンを変えるときは、`doc.sh` の pandoc の引数と `header.typ` を差し替える。前処理と生成の章はそのまま使える
- ベースの版を上げるときは `docker/doc/Dockerfile` のタグを変え、PDF の見た目を確かめる
