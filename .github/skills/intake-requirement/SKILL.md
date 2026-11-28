---
name: intake-requirement
description: 新しい要求・変更要求・作業中の気づきを docs/requirements/REQ-xxx.md に proposed として登録する。「こういう機能がほしい」「要件を追加」「変更カード」と言われたとき、または実装中に新しい要求・制約を見つけたときに使う。
---

# intake-requirement

要求を**受け付けるだけ**のスキル。取り込み判断(accepted 以降)は start-phase で行う。

## 手順

1. 既存の REQ を確認する
   - `docs/requirements/REQ-*.md` を読み、重複・関連がないか確認する
   - 既存 REQ の変更にあたる場合は、新規作成ではなくその REQ を `changed` にし、本文末の変更履歴に追記する
2. 新規の場合
   - 最大番号 + 1 で `docs/requirements/REQ-xxx.md` を `_template.md` から作成
   - `state: proposed`、`source:` に出どころ(人の依頼 / 変更カード / phaseXX results)と日付
   - 受け入れ基準は分かる範囲で。分からないことは「未確定事項」に書く(推測で埋めない)
3. `changed` にした場合
   - その REQ を参照している設計書(`reqs:`)、テスト名、進行中フェーズの prompt を洗い出し、影響箇所として人に示す
   - 進行中フェーズに影響するなら、prompt への Addendum を提案する
4. `docs/status.md` の「取り込み待ちの要件」に追加する
5. 人に登録内容を示す(実装には着手しない)
