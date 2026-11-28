# Status

> 「今」だけを書く。経緯は results に任せる。フェーズ境界と、状況が変わったときに上書きする。

## 現在

- マイルストーン: **M1(試作機)**
- フェーズ: **phase01a(in-progress)** — ホスト・QEMU・CI で "hello"(ブランチ `phase/01a-host-qemu-ci`)
  - 親: phase01(`docs/prompts/phase01.md`、Step 0 完了・承認済み、01a / 01b に分割)。phase01b は 01a を閉じてから prompt を作る
- 段階: phase01a の prompt 作成済み(`docs/prompts/phase01a.md`、**未承認**)/ Step 0 未着手
- 次にやること: phase01a の prompt の承認を得る → Step 0(CI と同じ uid での動作確認、`BUILDER_IMAGE` の変更先)を行い、`docs/results/phase01a.md` に書いて承認を待つ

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

- ハーネスの改善候補(phase01 Step 0 で発見、harness ブランチで直すか未決): `in_builder` が `-u` で entrypoint を通らない / `builder-info` の QEMU 検出(`docs/results/phase01.md`)
- 設計書 PDF のエンジン(phase02)
- KiCad 用コンテナイメージ(phase03)
- 保存形式(phase08)
