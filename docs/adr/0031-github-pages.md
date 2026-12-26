---
id: ADR-0031
title: 紹介とガイドのサイトを、今ある pandoc のイメージで作り、main から GitHub Pages に公開する
status: accepted
date: 2026-12-26
reqs: []
supersedes:
---

## 背景

初めて見る人が、何をするものかを知り、作るかどうかを決め、作り始められる入口がほしい(wurly200a の依頼、会話、2026-12-26。task-20261226-github-pages)。
ガイドとマニュアルは `docs/` の Markdown にある。サイトのために同じ文章を 2 つ持ちたくない。

## 選択肢

1. 今ある pandoc のイメージ(ADR-0012)と、小さい Python で組み立てる — 依存が増えず、手元と CI で同じものができる / ひな形とリンクの直しを自分で持つ
2. Material for MkDocs — 見た目と検索がそろっている / 保守だけの段階に入っている。依存が増える
3. Jekyll(GitHub Pages の標準)— 設定が少ない / 手元で同じものを作るのに Ruby の環境が要る

## 決定

- **1**。`scripts/run.sh site` が `build/site/` に作る。載せるのは、トップページ(`site/index.html`)、ガイド 4 ページ、マニュアル。ガイドとマニュアルは `docs/` の Markdown をそのまま変換する
- サイトにないファイルへのリンクは GitHub へ向ける。サイトの中のリンク・画像・見出しが切れていれば失敗にする
- PR では `ci` の `site` で確かめるだけにし、公開は `.github/workflows/pages.yml` が main への push で行う。書き込みの権限は公開のジョブだけに付ける
- Pages を有効にするのは wurly200a(リポジトリの設定)。有効でない間は、公開を飛ばして成功にする
- アクセス解析、外部のフォント、外部のスクリプトは使わない

(wurly200a が #205 をマージ、2026-12-26)

## 理由と影響

- 測った値(2026-12-26): 6 ページを約 1 秒で作れる。画像を入れて 2.7 MB
- ガイドは main を `git clone` する手順なので、サイトも Release ではなく main に合わせる。`docs/` の変更は、マージするとすぐ公開される
- ページを足すときは `scripts/lib/site.py` の `PAGES` に書く
