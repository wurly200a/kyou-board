# task-YYYYMMDD-<slug> 結果: <タイトル>

- 期間: YYYY-MM-DD 〜 YYYY-MM-DD
- prompt: `docs/prompts/task-YYYYMMDD-<slug>.md`(Addendum の有無: あり/なし)

## Step 0 の結果

<!-- prompt に Step 0 がある場合だけ。なければこの節を消す -->

<調査結果、選択肢と推奨、やることの一覧。人の承認内容は prompt の Addendum に、ユーザー名と根拠を付けて書く(docs/workflow.md §2「人の書き方」)>

## 要約

<何ができたか、何が変わったか。3 行以内>

## PR

<!-- 閉じるときにまとめて書く。材料: gh pr list --state merged --search "task-YYYYMMDD-<slug> in:title" -->

| 内容 | PR |
|---|---|
| prompt | #<番号> |
| <やること> | #<番号> |

## 判断と理由

- <採用した方式、捨てた選択肢、理由。ADR を書いた場合はリンク。人が決めたものは「(<ユーザー名> の判断、#<PR>、YYYY-MM-DD)」>

## 確かめたこと

- <`scripts/run.sh` のタスク、`captures/` のパス、確認手順>

## 問題・学び

- <うまくいかなかったこと、次に活かすこと>

## 持ち越し

- <残したこと。roadmap の「フェーズ未割当の課題」に積んだ U-番号>
