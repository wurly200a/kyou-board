# Status

> 「今」だけを書く。経緯は results に任せる。フェーズ境界と、状況が変わったときに上書きする。

## 現在

- マイルストーン: **M1(試作機)**
- フェーズ: **phase02(planned)** — 設計書の PDF 化と Release、要件の突き合わせ
  - 直前: phase01 は done(子 01a・01b とも done。`docs/results/phase01.md`、`phase01a.md`、`phase01b.md`)
- 段階: phase02 の prompt は未作成
- 次にやること:
  1. 人が PR をマージする(下の「オープン中の PR」。#2 → phase01 の PR の順)
  2. マージ後、`docs/procedures/start-phase.md` で `docs/prompts/phase02.md` を作る(以後は workflow.md §7 の Step ごとの小さな PR)
- 実機: ボードには kyou-board のファームウェアが入っている。書き込み・確認は `flash` → `monitor`(`docs/results/phase01.md`「実機確認の手順と結果」)

## オープン中の PR

- #2 `harness` → main(ハーネスの変更 #1 の取り込み。マージコミット)
- phase01 全体: `phase/01b-device` → main(phase01・01a・01b をまとめた長いブランチ。小さな PR の運用より前に作ったため、例外として 1 つの PR にする。#2 に依存)

## ブロッカー

- なし

## 取り込み待ちの要件(proposed)

- なし

## 要件の状態集計

`scripts/run.sh check` の出力を参照(現時点: planned 12、verified 6)。

## 文書の未反映リスト

> 実装に対して設計書・配線・回路図の更新が追いついていないもの。

- `docs/workflow.md` §5「ビルダーコンテナ」の既定イメージの記述が元のイメージ(`esp-idf-v5.5`)のまま(ハーネスの文書なので phase ブランチでは直さない。harness で「既定値は `scripts/lib/builder.sh` を参照」に変えるかは人と相談)

## 未確定事項(プロジェクト全体)

- ハーネスの改善候補: `builder-info` の QEMU 検出(新イメージでは PATH 上にあるので実害なし)
- 設計書 PDF のエンジン(phase02)
- KiCad 用コンテナイメージ(phase03)
- 保存形式(phase08)
