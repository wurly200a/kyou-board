# Phase 02: 設計書の PDF 化と Release、要件の突き合わせ

- 作成日: 2026-11-28
- 対象 REQ: [REQ-108](../requirements/REQ-108.md)
- 設計書更新範囲: `docs/architecture/08-build-test-ci.md`(文書用コンテナ、doc・trace のタスク、成果物)、`docs/architecture/01-requirements.md` と `10-traceability.md`(自動生成の章の置き場の説明だけ。中身は生成する)、ADR(PDF エンジンと文書用イメージの決定。ADR-0008 は書き換えず、新しい ADR で補う)
- 親フェーズ: なし

## 目的

`docs/architecture/` の分割した Markdown を `book.yaml` の順で 1 つの PDF にし、`scripts/run.sh` で生成できるようにする。
要求一覧とトレーサビリティの章を `docs/requirements/` などから自動生成して PDF に差し込み、PR ごとに CI の artifact、タグで Release に添付する。

## 前提・既知の事実

- ADR-0008(accepted): PDF 化は pandoc。**ビルダーイメージには入れず、文書用の別コンテナ**で実行する(run.sh の doc タスク)。PDF エンジンは phase02 で決める
- `docs/architecture/book.yaml`: 結合順と `generated: true` の章(`01-requirements.md`、`10-traceability.md`)。生成した章は `build/doc/` に出力し、PDF 化のときに差し込む(手で編集しない。workflow.md §4)
- 設計書の各ファイルには front matter の `reqs:` と `state:`(draft / agreed / implemented)がある。PDF では **draft の章に「未確定」の印**を付ける(workflow.md §4)
- PDF に入れるもの: 生成日時、git ハッシュ、REQ の状態集計(workflow.md §4、[REQ-108](../requirements/REQ-108.md))
- REQ の状態集計は `scripts/tasks/check.sh` がすでに計算している(front matter の読み取り `fm` もそこにある)
- トレーサビリティの材料(workflow.md §3): REQ の front matter(`state`、`phase`)、設計書の `reqs:`、テスト名の REQ ID(GoogleTest は `Req101_HelloMessage` の形。`docs/architecture/08-build-test-ci.md`)、results の REQ リンク。突き合わせのずれは CI で**失敗ではなく警告**
- CI: `.github/workflows/ci.yml` は `scripts/tasks/ci.sh` の steps と同じ並びで 1 タスク 1 ステップ(並びの一致は `check` が検査)。`workflow_call` で他の workflow(Release など)から呼べる。ログと `captures/` を artifact にしている
- `.gitignore` で `build/`、`dist/` は管理外
- 図: 現時点で `docs/architecture/` に mermaid はない(2026-11-28、grep で確認)。workflow.md には mermaid がある(設計書ではないので PDF の対象外)
- ハーネス(run.sh・check・CI)の変更は `harness-change/<slug>` → harness で行う(AGENTS.md)。ただし phase01a では、プロジェクト固有のタスク(build、test、sim-test)を phase の作業として足している。doc・trace の CI ステップがどちらに当たるかは Step 0 で人に確認する

## Step 0: 調査・計画(ここまでやって止まる)

- 調べること
  - PDF エンジンの候補を、**実際に変換して**比べる(サンプル: `docs/architecture/` の 2〜3 章。日本語、表、コードブロック、長い行):
    1. pandoc + LaTeX(LuaLaTeX + luatex-ja、または XeLaTeX + xeCJK)
    2. pandoc + HTML → PDF(WeasyPrint、または Chromium)
    3. pandoc → Typst
    - 見ること: 日本語の表示(フォント、禁則)、表の崩れ、コードブロックの折り返し、変換時間、イメージのサイズ
  - 文書用イメージの候補: 公開イメージ(例: `pandoc/latex`、`pandoc/typst` 系)にフォントを足す / 自前で作って ghcr に置く。サイズと取得時間を測る
  - 日本語フォント(Noto CJK / IPAex など)のライセンスと、イメージへの入れ方
  - 生成する章(要求一覧、トレーサビリティ)の表の形と、材料ごとの読み取り方(テスト名の REQ ID の拾い方を含む)
  - 生成スクリプトの言語(bash + awk で `check.sh` と揃える / 文書用イメージ内の Python など)
  - Release: タグ(`m1` など)で動く workflow の形(`ci.yml` を `workflow_call` で呼び、PDF とファームウェアを添付)。権限(`contents: write`)
- 決めること(選択肢と推奨を提示)
  - PDF エンジンと文書用イメージ(新しい ADR)
  - 表紙・メタデータ(生成日時、git ハッシュ、REQ 状態集計)と「未確定」の印の出し方
  - トレーサビリティの章の列(例: REQ × 状態 × フェーズ × 設計書の章 × テスト × results)と、警告にするずれの種類
  - mermaid 等の図の扱い([REQ-108](../requirements/REQ-108.md) の未確定事項。今は図がないので「今回は扱わない」も選択肢)
  - doc・trace の CI ステップと Release の workflow を、phase の作業で入れるか harness で入れるか
  - Release の動作確認の方法(本番のタグ `m1` は M1 完了時に打つ。確認用のタグを打つか、`workflow_dispatch` で確かめるか)
- 結果は `docs/results/phase02.md` の「Step 0 の結果」に書く
- 作業計画(Step 1 以降の一覧。Step ごとにマージ条件と依存する Step)を提示する。
  Step が 6 つを超える、または別々に使える成果物が複数あるなら分割案も出す
- PR を出して承認を待つ(マージが承認)

<!-- 以下は見込み。Step 0 の作業計画で確定する -->

## Step 1: 文書用コンテナと doc タスク

- やること: 文書用イメージの用意(Step 0 の決定どおり)、`scripts/lib/` にコンテナ実行の関数(`in_builder` に倣う)、
  `scripts/tasks/doc.sh`(`book.yaml` の順で結合 → `build/doc/kyou-board-architecture.pdf`)。
  表紙に生成日時・git ハッシュ・REQ 状態集計、draft の章に「未確定」の印。生成の章はこの Step では仮の内容(現在のファイル)でよい
- マージ条件: 追加のみ(新しいタスクを足すだけ。`ci` からはまだ呼ばない)
- 完了確認: `scripts/run.sh doc` で PDF ができ、日本語が正しく出る(PDF を `captures/phase02/` に置き、ページの画像で確認)

## Step 2: 要求一覧とトレーサビリティの生成

- やること: 生成スクリプト(`build/doc/01-requirements.md`、`build/doc/10-traceability.md`)と、`doc` での差し込み。
  ずれの検出を警告として出すタスク(例: `scripts/run.sh trace`)
- マージ条件: 追加のみ(`doc` の出力が変わるだけ。`ci` からはまだ呼ばない)
- 完了確認: 生成した章に全 REQ が並び、状態・フェーズ・設計書の章・テストが突き合わさっている。わざとずらした入力で警告が出る

## Step 3: CI に組み込む

- やること: `ci.sh` と `ci.yml` に doc(と trace)のステップ、PDF を artifact に。Step 0 の決定によっては harness への PR
- マージ条件: 動作変更(PR の CI で PDF の artifact ができることを示す)
- 完了確認: PR の CI が通り、artifact に PDF がある

## Step 4: Release の workflow(承認)

- やること: タグで動く workflow(`ci.yml` を `workflow_call` で呼び、PDF とファームウェアを Release に添付)。
  動作確認は Step 0 で決めた方法で、**人の承認を得てから**行う(タグ・Release は外から見えるため)
- マージ条件: 動作変更(タグを打たない限り動かない)
- 完了確認: 確認用の実行で、Release(または相当の成果物)に PDF とファームウェアが付く

## Step 5: 設計書・REQ の整合

- やること: `08-build-test-ci.md`(コンテナ表、タスク、成果物)、新しい ADR、`.vscode/tasks.json` に doc、[REQ-108](../requirements/REQ-108.md) の受け入れ基準と状態
- マージ条件: 文書のみ
- 完了確認: `scripts/run.sh ci` が通る

## 完了条件

- 対象 REQ の受け入れ基準:
  - [REQ-108](../requirements/REQ-108.md):
    - `book.yaml` の順で結合した PDF が run.sh で生成できる(日本語が正しく出る)
    - PDF に生成日時・git ハッシュ・REQ 状態集計が入る
    - PR ごとに artifact、タグで Release に添付される
    - 要求一覧とトレーサビリティの章が自動生成される
- `scripts/run.sh ci` が手元で通り、GitHub Actions も通る

## 範囲外

- 回路図(KiCad)と画面スナップショットの章(phase03)
- マイルストーンのタグ `m1` を打つこと(M1 完了時)
- 設計書の中身の書き直し(生成の章と、このフェーズで変わる 08 章・ADR を除く)

<!-- 承認(確定)後は本文を書き換えない。範囲の変更・Step 0 の承認内容は Addendum として末尾に追記する -->

## Addendum 2026-11-28: Step 0 の承認

人の返答(2026-11-28): 「1-6 は提案の通り進めてください」。Step 0 の PR(#14)は、この Addendum を足す前にマージされたため、Step 1 の PR で追記する。

承認された内容(詳細は `docs/results/phase02.md`「Step 0 の結果」):

1. PDF エンジンは Typst。文書用イメージは `pandoc/typst:3.14` + Noto CJK を実行時に `docker build`(ADR-0012)
2. 表紙(生成日時・git ハッシュ・REQ 状態集計)と draft の印は、前処理で素の Markdown にして入れる
3. トレーサビリティの章の列は REQ・タイトル・状態・フェーズ・設計書の章・テスト・results。ずれは警告(CI では失敗にしない)
4. 図(mermaid)は今回扱わない([REQ-108](../requirements/REQ-108.md) の未確定事項に残す)
5. doc・trace のタスクと CI・Release は phase の作業として main に入れる。harness への移植は close-phase で候補として記録する
6. Release の確認は `workflow_dispatch` で draft の Release を作って確かめ、確かめたら消す

作業計画は Step 1〜5(分割しない)。Step 1〜5 の内容は results の作業計画を正とする(本文の見込みの Step と同じ並び)。
