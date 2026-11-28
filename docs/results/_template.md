# Phase XX 結果: <タイトル>

- 期間: YYYY-MM-DD 〜 YYYY-MM-DD
- prompt: `docs/prompts/phaseXX.md`(Addendum の有無: あり/なし)

## Step 0 の結果

<調査結果、選択肢と推奨、作業計画(Step 1 以降。Step ごとにマージ条件と依存する Step)、分割案。
人の承認内容は prompt の Addendum に書く>

## 要約

<何ができるようになったか、3行以内>

## PR

| Step | PR | マージ条件 |
|---|---|---|
| prompt | #<番号> | 文書のみ |
| Step 1 | #<番号> | <型> |

## REQ 達成状況

| REQ | 結果状態 | 根拠(テスト名・確認手順・ログ) |
|---|---|---|
| [REQ-xxx](../requirements/REQ-xxx.md) | implemented / verified / 持ち越し | `test_reqxxx_...`, `logs/test.log`, `captures/<名前>/...` |

## 判断と理由

- <採用した方式、捨てた選択肢、理由。ADR を書いた場合はリンク>

## 設計書・文書の更新

- 更新: <ファイル>
- 未反映(status.md の未反映リストへ): <内容>

## 新規提案 REQ

- <作業中に見つかった要求・制約。proposed として登録した REQ をリンクで>

## 証拠

- `captures/<名前>/`: <何があるか>(git 管理外)
- コミットした証拠: <`docs/images/...`、`docs/hw/photos/...`>
- 出し直しに使うスクリプト: <`scripts/...`>

## 問題・学び

- ハーネスに反映したこと: <`harness:` コミット、または「なし」>

- <うまくいかなかったこと、次に活かすこと>

## 次フェーズへの申し送り

- <未解決事項、注意点>
