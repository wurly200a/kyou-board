# task-YYYYMMDD-<slug>: <タイトル>

- 作成日: YYYY-MM-DD
- 種類: ハーネスの改善 / リポジトリの設定 / 調査 / 保守 / その他(<内容>)
- 出所: U-<番号> / <PR、results、会話など>
- 関係する REQ: なし / [REQ-xxx](../requirements/REQ-xxx.md)

## 目的

<この作業で何ができるようになるか、何が変わるか。1〜3 行>

## 前提・既知の事実

<分かっていること(再調査不要なもの)。推定は推定と書く>

## Step 0: 調査・計画(ここまでやって止まる)

<!-- 調べてから決めることがある場合だけ書く。なければこの節を消す -->

- <調べること / 決めること(選択肢と推奨を提示)>
- 結果は `docs/results/task-YYYYMMDD-<slug>.md` の「Step 0 の結果」に書き、PR を出して承認を待つ(マージが承認)

## やること

<!-- 1 PR = 1 項目が基本。ハーネスの変更は harness-change/<slug>、それ以外は t/<slug>/<作業の slug> -->

1. <やること>(ブランチ: `harness-change/<slug>` / `t/<slug>/<作業の slug>`、PR の base: harness / main)
   - 完了確認: `scripts/run.sh <task>` が通る / <確認手順>

## 完了条件

- <何が満たされたら閉じるか>
- 作業がすべて main に入っている(harness ブランチがあれば、harness → main の取り込みまで)
- `scripts/run.sh ci` が通る

## 範囲外

- <やらないこと>

<!-- 承認(確定)後は本文を書き換えない。範囲の変更は Addendum として末尾に追記する -->
