# Status

> 「今」だけを書く。経緯は results に任せる。フェーズ境界と、状況が変わったときに上書きする。

## 現在

- マイルストーン: **M1(試作機)**
- フェーズ: **phase01b(in-progress)** — 実機への書き込み、シリアルモニタ、常駐タスクの起動・停止
  - 親: phase01(`docs/prompts/phase01.md`、01a / 01b に分割)。phase01a は done(`docs/results/phase01a.md`)
- 段階: phase01b の prompt 承認済み(2026-11-28 確定)/ Step 0 承認済み / **Step 1 着手**(ブランチ `phase/01b-device`、phase01a の上に積む)
- 次にやること: Step 1(flash / monitor / backup-flash、ADR-0011)→ Step 2(承認: 実機への書き込み)

## ブロッカー

- なし

## 取り込み待ちの要件(proposed)

- なし

## 要件の状態集計

`scripts/run.sh check` の出力を参照(現時点: planned 14、verified 4)。

## 文書の未反映リスト

> 実装に対して設計書・配線・回路図の更新が追いついていないもの。

- `docs/workflow.md` §5「ビルダーコンテナ」の既定イメージの記述が元のイメージ(`esp-idf-v5.5`)のまま(ハーネスの文書なので phase ブランチでは直さない。harness で「既定値は `scripts/lib/builder.sh` を参照」に変えるかは人と相談)

## 未確定事項(プロジェクト全体)

- ハーネスの改善候補: `builder-info` の QEMU 検出(新イメージでは PATH 上にあるので実害なし)
- 実機の USB シリアルをビルダーコンテナに渡す方法(phase01b の Step 0)
- 設計書 PDF のエンジン(phase02)
- KiCad 用コンテナイメージ(phase03)
- 保存形式(phase08)
