# Status

> 「今」だけを書く。経緯は results に任せる。フェーズ境界と、状況が変わったときに上書きする。

## 現在

- マイルストーン: **M1(試作機)**
- フェーズ: **phase01(in-progress)** — 開発基盤(ブランチ `phase/01-dev-foundation`)
- 段階: prompt 承認済み(2026-11-28 確定)/ Step 0 完了・**承認待ち**(結果: `docs/results/phase01.md`「Step 0 の結果」)
- 次にやること: Step 0 の承認(分割 01a / 01b、決定 1〜6、特にビルダーイメージの補い方)を得て、prompt に Addendum を書く。分割なら roadmap に 01a / 01b を追加し、REQ の `phase:` を書き換え、phase01a の prompt を作る

## ブロッカー

- なし

## 取り込み待ちの要件(proposed)

- なし

## 要件の状態集計

`scripts/run.sh check` の出力を参照(現時点: planned 18)。

## 文書の未反映リスト

> 実装に対して設計書・配線・回路図の更新が追いついていないもの。

- なし

## 未確定事項(プロジェクト全体)

- ビルダーイメージへの QEMU・GoogleTest の補い方(phase01 Step 0 で確認済み: どちらもイメージに無い。方式は承認待ち)
- 設計書 PDF のエンジン(phase02)
- KiCad 用コンテナイメージ(phase03)
- 保存形式(phase08)
