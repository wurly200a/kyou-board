---
id: ADR-0017
title: 回路図の画像はコミットし、CI で今の回路図と同じかを確かめる
status: accepted
date: 2026-12-12
reqs: [REQ-112]
supersedes:
---

## 背景

回路図を設計書の PDF に入れる必要があった([REQ-112](../requirements/REQ-112.md))。回路図の画像を作るには KiCad のイメージ(圧縮 812MB)が要る。
また、KiCad の SVG は図面の枠を外しても A4 全体の大きさで出るので、そのまま PDF に入れると回路図が小さく、ピン名が読めない。
調査: `docs/results/phase04.md`(調査 5)、`docs/results/phase04c.md`(調査 1)。

## 選択肢

1. 画像を `docs/images/schematic/` にコミットする。`doc` はそれを読む。CI の `hw` ジョブが描き直して、コミット済みと同じかを確かめる
   — `doc` ジョブに KiCad のイメージが要らない。GitHub 上でも見える / 回路図を変えたら `schematic` を実行してコミットする手間がある
2. `doc` が毎回 KiCad で描く — 手間がない / 文書だけの PR でも KiCad のイメージの取得が要る

## 決定

1 にする([ADR-0015](0015-committed-screen-snapshots.md) の画面スナップショットと同じ形)。

- 画像は `kicad-cli sch export svg --exclude-drawing-sheet --no-background-color` で出し、`scripts/lib/svg_crop.py` で絵のある範囲(余白 5mm)に切り詰め、`<title>` の日時を消す
- `scripts/run.sh schematic` が書き直し、`scripts/run.sh schematic-check` が同じかを確かめる(CI のジョブ `hw`。領域 `hw` に `docs/images/schematic/` も入れる)

## 理由と影響

- 日時を消すと、同じ回路図からは同じバイト列になる(phase04c の調査 1 で確認)
- 切り詰めは、SVG の座標(path の `d`、rect、circle)が絶対値の mm であることに頼っている。KiCad の版を上げて SVG の書き方が変わったら、`svg_crop.py` を見直す
- 回路図を変えて画像を書き直し忘れると、CI の `schematic-check` が失敗する
