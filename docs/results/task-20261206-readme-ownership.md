# task-20261206-readme-ownership 結果: README をプロジェクトのものにし、ハーネスの説明を移す

- 期間: 2026-12-06 〜 2026-12-06
- prompt: `docs/prompts/task-20261206-readme-ownership.md`(Addendum の有無: あり。2026-12-06「文書の地図を docs/README.md にする」)

## 要約

最上位の README をプロジェクトのもの(製品の説明と、ハーネスへのリンク)にした(`docs/workflow.md` §2「README.md」)。
ハーネスの説明は、文書の地図 `docs/README.md`(新規、ハーネスのもの。GitHub で `docs/` を開くと表示される)と `docs/workflow.md` に移した。
文書の分類の表とディレクトリの表から、各ファイル・ディレクトリにリンクで飛べる。workflow.md の §0 は節の目次にした。

## PR

| 内容 | PR |
|---|---|
| prompt(wurly200a が 2026-12-06 にマージ) | #79 |
| Addendum: 文書の地図を docs/README.md にする(wurly200a が 2026-12-06 にマージ) | #81 |
| 文書の地図、workflow.md の目次と README の扱い、kickoff の README の手順(`harness:`。wurly200a が 2026-12-06 にマージ) | #80 |
| README からハーネスの説明を除き、リンクに置き換える(wurly200a が 2026-12-06 にマージ) | #82 |

## 判断と理由

- README はプロジェクトのものとし、ハーネスの説明の移し先は workflow.md とした(wurly200a の回答、会話、2026-12-06)。
  それまで README は作法に定めがないまま `harness:` のコミットで変えられ、製品の説明とハーネスの説明が混ざっていた。
- 移し先を、文書の地図 `docs/README.md` と workflow.md に分けた(wurly200a の指摘と了承、#80 について会話、2026-12-06。#81 の Addendum)。
  最初の #80 では文書の説明を workflow.md §0・§2 に置いたが、§1 の後に長く出てきて分かりにくく、リンクにも飛びづらかった。
  GitHub は `docs/` を開くと `docs/README.md` を表示するので、リポジトリのトップから 1 クリックで地図に届く。
- workflow.md の節は並べ替えず、§0 を目次にした。確定した prompt・results が § の番号で参照していて、並べ替えると過去の記録の参照先がずれるため。
- `docs/README.md` はハーネスの必須ファイルにした(#81 の Addendum)。最上位の README は必須にしていない(プロジェクトのもののため)。
- #82 のタイトルは `harness:` で始めなかった。README と `docs/harness-publishing.md` はどちらもプロジェクトのファイルで、harness ブランチに移す対象ではないため。

## 確かめたこと

- #80・#82 のブランチで `scripts/run.sh ci` が通った(check の警告は既知の `docs/deliverables.md` の未記入 1 件だけ)。この close のブランチでも通した。
- `docs/README.md`(32 件)、workflow.md に足したリンク、README のリンクが、すべて存在するファイル・ディレクトリを指すことをスクリプトで確かめた。
  workflow.md にもともとある作法の例(例として書いた架空のリンク 4 件)は対象外。
- workflow.md の目次のアンカー 9 件が、GitHub が描画した HTML の見出しの id と一致することを確かめた
  (`gh api -H "Accept: application/vnd.github.html" repos/<owner>/<repo>/contents/docs/workflow.md?ref=<branch>`)。
- GitHub 上での見え方は wurly200a が確かめて #80 をマージした(会話、2026-12-06)。

## 問題・学び

- 文書の置き場所を決めるとき、ファイルの中の位置(何番目の節か)と、GitHub 上で何クリックで届くかを先に考えるとよかった。
  #80 を一度作ってから、Addendum で移し先を変えることになった。

## 持ち越し

- README の先頭を製品の今の姿にする書き直しと、`docs/deliverables.md` の中身: phase04 の Step 1。
- `AGENTS.md` の「セッション開始時に必ず読む」に文書の地図を足すかどうか: 範囲外として残した(必要になったら小さな PR か task にする)。
- harness ブランチへの公開: 「未」のまま閉じる(#80 のコミット 7311370。`scripts/run.sh harness-sync` に出る)。移すときに、harness ブランチの README
  (今は kyou-board の製品の説明が載っている)をキックオフの状態の汎用の README にするかを決める。移すタイミングは wurly200a が決める。
