# task-20261206-readme-ownership: README をプロジェクトのものにし、ハーネスの説明を workflow.md に移す

- 作成日: 2026-12-06
- 種類: ハーネス
- 出所: 会話(wurly200a の依頼と回答、2026-12-06)
- 関係する REQ: なし

## 目的

README をプロジェクトのもの(製品の顔)にし、ハーネスの説明(文書の分類、実行の窓口、ディレクトリの構成)は `docs/workflow.md` に移す。
移した先では、文書の分類の表から各ファイル・ディレクトリにリンクで飛べるようにする。

## 前提・既知の事実

- きっかけ(wurly200a の依頼、会話、2026-12-06): README の「文書の 4 分類」の表で、場所がコード表記のパスだけでリンクがなく、ぱっと見で中身が分からない。
- README の今の扱い(調べた結果、2026-12-06):
  - 作法に定めがない。`scripts/tasks/check.sh` の必須ファイルにも `.harness/required-files` にもなく、`docs/procedures/kickoff.md` にも README を書く手順がない。
    `docs/harness-publishing.md` に「main と harness で中身が違うファイル(README など)」とあるだけ。
  - 実際には、ハーネスのファイルとして扱われてきた。main での README の変更は、最初のキックオフ(8f39a0b)を除いてすべて `harness:` のコミット。
    harness ブランチの README との違いは #77 の 2 行だけ(harness ブランチの README にも kyou-board の製品の説明が載っている)。
  - 中身は混ざっている。先頭は製品の説明(ESP32、OLED、ゴミ出し)、続く「開発の進め方」はマイルストーンの表(このプロジェクト固有)とハーネスの説明、
    「文書の 4 分類」「実行の窓口」はハーネスの説明。「ディレクトリ」はハーネスのもの(`AGENTS.md`、`docs/workflow.md`、`scripts/run.sh` など)と
    このプロジェクトのもの(`docs/hw/`、`facilitator/` など)が混ざっている。
- 決めたこと(wurly200a の回答、会話、2026-12-06):
  1. README はプロジェクトのものとする。
  2. ハーネスの説明の移し先は `docs/workflow.md`。
- 続く予定(この task の範囲外): phase04 の Step 1 で、README の先頭を製品の今の姿(写真、今できること、試し方)にし、`docs/deliverables.md` に README を成果物として書く
  (task-20261206-deliverables の results の「持ち越し」)。

## やること

1. ハーネスの説明を workflow.md に移し、README の扱いを作法に書く(ブランチ: main から `harness-change/readme-ownership`)
   - `docs/workflow.md`: ハーネスの全体像の節を作り、README にあったハーネスの説明を移す。
     - 文書の分類の表: 場所を各ファイル・ディレクトリへのリンクにする(§2 の表と 1 つにまとめるか、全体像の節に置いて §2 から参照するかは作業で決める)。
     - 実行の窓口(`scripts/run.sh` の主なコマンド、ログ、`captures/`、バックエンド)の要約。§5 と重なるところは §5 に任せる。
     - ハーネスのディレクトリの構成(リンク付き)。プロジェクト固有のもの(`docs/hw/` など)は含めない。
   - `docs/workflow.md` §2 に、README はプロジェクトのものであること(製品の説明と、ハーネスの文書へのリンクを置く。ハーネスの説明は workflow.md に置く)を書く。
   - `docs/procedures/kickoff.md`: キックオフで README を書く手順を足す(製品の説明と、`AGENTS.md`・`docs/workflow.md` へのリンク)。
   - README はこの PR で変えない(プロジェクトのものになるため。ハーネスの変更とプロジェクトの変更を 1 つの PR に混ぜない)。
     この PR のマージから 2 の PR のマージまで、README と workflow.md に同じ説明が重なって置かれる。
   - 完了確認: `scripts/run.sh ci` が通る。workflow.md のリンクが GitHub 上で辿れる(リンク先が存在する)。
2. README からハーネスの説明を除く(ブランチ: main から `t/readme-ownership/readme`。1 のマージ後)
   - 「文書の 4 分類」「実行の窓口」と、ディレクトリのうちハーネスのものを README から除き、`AGENTS.md`・`docs/workflow.md` の該当する節へのリンクに置き換える。
   - このプロジェクト固有のもの(製品の説明、マイルストーンの表、`docs/hw/` などのディレクトリ)は README に残す。製品の今の姿への書き直しはしない(phase04)。
   - README からの文書の参照(`docs/roadmap.md`、`docs/status.md` など)はリンクにする。
   - `docs/harness-publishing.md`: README はプロジェクトのもので、harness ブランチに移さないことを書く。
   - 完了確認: `scripts/run.sh ci` が通る。README のリンクが辿れる。

## 完了条件

- 1 と 2 が main に入っている。
- `scripts/run.sh ci` が通る。

## 範囲外

- README の先頭を製品の今の姿にする書き直しと、`docs/deliverables.md` の中身(phase04 の Step 1)。
- check でのリンクの検査(REQ-ID のリンク以外)。
- harness ブランチへの公開(「未」のまま閉じる。移すときに、harness ブランチの README をどうするか(キックオフの状態の汎用の README にするかなど)を決める。移すタイミングは wurly200a が決める)。

<!-- 承認(確定)後は本文を書き換えない。範囲の変更は Addendum として末尾に追記する。
     形: ## Addendum YYYY-MM-DD: <見出し> の下に箇条書き。回答・承認は「(<ユーザー名> の回答、#<PR> のコメント、YYYY-MM-DD)」のように、
     @ を付けないユーザー名と根拠を書く(docs/workflow.md §2「人の書き方」) -->

## Addendum 2026-12-06: 文書の地図を docs/README.md にする

- きっかけ(wurly200a の指摘、#80 について会話、2026-12-06): workflow.md の中では文書の説明が §1(一周の流れ)の後に長く出てきて分かりにくい。
  文書を重視しているので、サマリーか文書を先に置きたい。リンクにも飛びづらい。
- 変更(wurly200a の了承、会話、2026-12-06):
  - やること 1 の移し先のうち、文書の分類(サマリー、表、各文書の役割とリンク)とディレクトリの表は、`docs/README.md`(新規、ハーネスのもの。「文書の地図」)に置く。
    GitHub で `docs/` を開くと一覧の下に表示されるので、リポジトリのトップから 1 クリックで届く。
  - `docs/workflow.md` は作法に絞る: §0 は文書の地図への案内と節の目次、§2 は更新のルール、§5 は実行の窓口。
  - workflow.md の節は並べ替えない(確定した prompt・results が § の番号で参照しているため)。
  - §2「README.md」に、最上位の `README.md` はプロジェクトのもの、`docs/README.md` はハーネスのもの、と書く。
    `docs/README.md` はハーネスの必須ファイル(`scripts/tasks/check.sh` の `harness_files`)に足す。
  - やること 2 で README から置くリンクの先に、`docs/README.md` を含める。
