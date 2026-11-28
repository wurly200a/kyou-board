# Status

> 「今」だけを書く。経緯は results に任せる。フェーズ境界と、状況が変わったときに上書きする。

## 現在

- マイルストーン: **M1(試作機)**
- フェーズ: **phase01a(in-progress)** — ホスト・QEMU・CI で "hello"(ブランチ `phase/01a-host-qemu-ci`)
  - 親: phase01(`docs/prompts/phase01.md`、Step 0 完了・承認済み、01a / 01b に分割)。phase01b は 01a を閉じてから prompt を作る
- 段階: phase01a の prompt 承認済み(2026-11-28 確定)/ Step 0 承認済み / **Step 1〜5 完了**(手元の `run.sh ci` と GitHub Actions が通過)
- 次にやること: 人の確認後、`docs/procedures/close-phase.md` で phase01a を閉じる → phase01b の prompt を作る

## ブロッカー

- なし

## 取り込み待ちの要件(proposed)

- なし

## 要件の状態集計

`scripts/run.sh check` の出力を参照(現時点: planned 18)。

## 文書の未反映リスト

> 実装に対して設計書・配線・回路図の更新が追いついていないもの。

- `docs/workflow.md` §5「ビルダーコンテナ」の既定イメージの記述が元のイメージ(`esp-idf-v5.5`)のまま(ハーネスの文書なので phase ブランチでは直さない。harness で「既定値は `scripts/lib/builder.sh` を参照」に変えるかは人と相談)

## 未確定事項(プロジェクト全体)

- ハーネスの改善候補: `builder-info` の QEMU 検出(新イメージでは PATH 上にあるので実害なし)。`in_builder` の `-u` は phase01a Step 0 で問題なしと確認
- 設計書 PDF のエンジン(phase02)
- KiCad 用コンテナイメージ(phase03)
- 保存形式(phase08)
