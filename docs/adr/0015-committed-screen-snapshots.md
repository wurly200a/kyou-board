---
id: ADR-0015
title: 画面スナップショットはコミットし、CI で今のソースと同じかを確かめる
status: accepted
date: 2026-11-29
reqs: [REQ-111]
supersedes:
---

## 背景

phase03 では、設計書の PDF(`doc`)が毎回ホストをビルドして画面スナップショットを作っていた。
CI を領域ごとに絞る(harness #42、docs/workflow.md §5「CI の領域」)と、文書だけの PR でも `doc` のために
ビルダーの取得(約 115 秒)とホストのビルドが要り、文書の PR を速くできない。

## 選択肢

1. スナップショットを `docs/images/screens/` にコミットする。`doc` はそれを読む。ソースを変えた PR では CI が描き直して、コミット済みと同じかを確かめる
   — 文書だけの PR にビルダーが要らない。GitHub 上でも章の画像が見える / 画面を変えたら `snapshot` を実行してコミットする手間がある
2. 今のまま `doc` が毎回描く — 手間がない / 文書だけの PR でもビルダーの取得とホストのビルドが残る

## 決定

1 にする(人の判断、2026-11-29)。

- `scripts/run.sh snapshot` が `docs/images/screens/<名前>.png` を書き直す(画面を変えたら実行してコミットする)
- `scripts/run.sh snapshot-check`(CI のプログラムの領域)が、今のソースで描いたものとバイト単位で比べ、違えば失敗する
- `sim-test` は QEMU の画面をコミット済みの PNG と比べる。`doc` はコミット済みの PNG を読むだけ

## 理由と影響

- スナップショットは決定的(同じ入力から同じバイト列。phase03 Step 2)なので、バイト単位の比較で足りる
- 画面のコードを変えた PR は、`snapshot` の結果も同じ PR に入れないと CI が通らない。差分に PNG が入るので、画面の変化をレビューで見られる
- `.github/ci-areas` の program に `docs/images/screens/` を入れ、PNG だけを変えた PR でも `snapshot-check` が走るようにする
