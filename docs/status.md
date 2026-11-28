# Status

> 「今」だけを書く。経緯は results に任せる。フェーズ境界と、状況が変わったときに上書きする。

## 現在

- マイルストーン: **M1(試作機)**
- フェーズ: **phase01(未開始)** — 開発基盤
- 段階: キックオフ完了(要件・ADR・roadmap・設計書の骨格を作成済み)。phase01 の prompt は未作成
- 次にやること: `start-phase` スキルで phase01 の prompt を作成し、承認を得る

## ブロッカー

- なし

## 取り込み待ちの要件(proposed)

- なし

## 要件の状態集計

`scripts/run.sh check` の出力を参照(キックオフ時点: planned 18)。

## 文書の未反映リスト

> 実装に対して設計書・配線・回路図の更新が追いついていないもの。

- なし

## 未確定事項(プロジェクト全体)

- ビルダーイメージに QEMU が含まれるか(phase01 で `scripts/run.sh builder-info` で確認)
- 設計書 PDF のエンジン(phase02)
- KiCad 用コンテナイメージ(phase03)
- 保存形式(phase08)
- herdr バックエンドの起動部分(`scripts/backends/herdr.sh`、各自の環境で設定)
