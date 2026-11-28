---
name: close-phase
description: フェーズを終了する。results を書き、要件の状態・status・roadmap を更新し、文書の未反映を記録する。「フェーズを閉じて」「phaseXX 完了」と頼まれたときに使う。
---

# close-phase

フェーズの記録を残し、次のセッションが status.md だけで再開できる状態にするスキル。

## 手順

1. 完了条件を確認する
   - `docs/prompts/phaseXX.md` の完了条件と Addendum を読む
   - `scripts/run.sh ci` を実行し、`logs/ci.log` で成功を確認する(失敗なら閉じずに報告)
2. results を書く
   - `docs/results/_template.md` を元に `docs/results/phaseXX.md` を作成
   - REQ ごとの結果状態と **根拠**(テスト名、ログ、確認手順)を書く
   - 判断と理由。重要な判断は ADR にしてリンク
   - 作業中に見つけた要求・制約は「新規提案 REQ」に書き、`intake-requirement` で登録する
3. 要件の状態を更新する
   - 根拠があるものだけ `implemented` / `verified` にする
   - 持ち越しは `planned` のまま `phase:` を次フェーズに(人に確認)
4. 文書の未反映を記録する
   - `implemented` にした REQ について、`docs/architecture/` や `docs/hw/` に反映されているか確認
   - 反映されていないものは `docs/status.md` の「文書の未反映リスト」に追加(ここで無理に書かなくてよい)
5. 運用文書を更新する
   - `docs/roadmap.md`: 該当フェーズを `done`、必要なら後続フェーズを追加・修正
   - `docs/status.md`: 次のフェーズ、次にやること、取り込み待ち REQ、集計(`scripts/run.sh check` の出力)
6. コールドスタートテスト
   - 「AGENTS.md と status.md だけで次の作業が分かるか」を自分で確認し、不足があれば status.md を補う
7. 人に要約を提示し、コミットする(`docs: close phaseXX`)

## してはいけないこと

- 確定した prompt の本文を書き換える(訂正は Addendum)
- 根拠なしに REQ を implemented / verified にする
