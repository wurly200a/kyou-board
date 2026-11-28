# Status

> 「今」だけを書く。経緯は results に任せる。フェーズ境界と、状況が変わったときに上書きする。

## 現在

- マイルストーン: **M1(試作機)**
- フェーズ: **phase02(in-progress)** — 設計書の PDF 化と Release、要件の突き合わせ
  - 直前: phase01 は done(子 01a・01b とも done。`docs/results/phase01.md`、`phase01a.md`、`phase01b.md`)
- 段階: Step 3 / 5 PR 作成済み・マージ待ち(CI に trace・doc、PDF とファームウェアを artifact に)
- 次にやること:
  1. 人が Step 3 の PR(`p02/s3-ci`)をマージする
  2. マージ後、main から Step 4(`p02/s4-release`、Release の workflow。確認の前に承認を取る)
- 実機: ボードには kyou-board のファームウェアが入っている。書き込み・確認は `flash` → `monitor`(`docs/results/phase01.md`「実機確認の手順と結果」)

## オープン中の PR

- `p02/s3-ci` → main(phase02 Step 3)

## ブロッカー

- なし

## 取り込み待ちの要件(proposed)

- なし

## 要件の状態集計

`scripts/run.sh check` の出力を参照(現時点: planned 12、verified 6)。

## 文書の未反映リスト

> 実装に対して設計書・配線・回路図の更新が追いついていないもの。

- REQ-002(前の晩と当日の朝に知らせる)を `reqs:` に持つ設計書の章がない(`scripts/run.sh trace` の警告。章の割り当ては phase07 までに)
- `docs/workflow.md` §5「ビルダーコンテナ」の既定イメージの記述が元のイメージ(`esp-idf-v5.5`)のまま(ハーネスの文書なので phase ブランチでは直さない。harness で「既定値は `scripts/lib/builder.sh` を参照」に変えるかは人と相談)

## 未確定事項(プロジェクト全体)

- ハーネスの改善候補: `builder-info` の QEMU 検出(新イメージでは PATH 上にあるので実害なし)
- KiCad 用コンテナイメージ(phase03)
- 保存形式(phase08)
