# Status

> 「今」だけを書く。経緯は results に任せる。フェーズ境界と、状況が変わったときに上書きする。

## 現在

- マイルストーン: **M1(試作機)**
- フェーズ: **phase01(in-progress)** — 開発基盤(ブランチ `phase/01-dev-foundation`)
- 段階: prompt 作成済み(`docs/prompts/phase01.md`、push 済み・**未承認**)/ Step 0 未着手
- 次にやること: prompt の承認を得る(承認で確定)→ Step 0(調査・計画)を行い、結果を `docs/results/phase01.md` に書いて、分割の判断とあわせて再度承認を待つ

## ブロッカー

- なし(prompt の承認待ち)

## 取り込み待ちの要件(proposed)

- なし

## 要件の状態集計

`scripts/run.sh check` の出力を参照(現時点: planned 18)。

## 文書の未反映リスト

> 実装に対して設計書・配線・回路図の更新が追いついていないもの。

- なし

## 未確定事項(プロジェクト全体)

- ビルダーイメージに QEMU が含まれるか(phase01 Step 0 で `scripts/run.sh builder-info` で確認)
- 設計書 PDF のエンジン(phase02)
- KiCad 用コンテナイメージ(phase03)
- 保存形式(phase08)
