# 開発の作法(workflow)

この文書が作法の正本です。[`AGENTS.md`](../AGENTS.md) は入口と原則だけを持ち、細部はここを参照します。
ハーネス(作法・手順書・テンプレート・`scripts/run.sh`・check・CI)の説明はこの文書に置き、README には置かない(README はプロジェクトのもの。§2「README.md」)。

---

## 0. 全体像

AI エージェントと一緒に、**フェーズ単位の契約(prompt)と記録(results)**で進める。

- 一周の流れ: §1。計画の単位はマイルストーン → トラック(必要なときだけ)→ フェーズ(§1「マイルストーン・トラック・フェーズ」)
- 文書の分類と置き場所: §2(表から各ファイル・ディレクトリに飛べる)
- 実行の窓口 `scripts/run.sh`: §5
- Git と PR: §7、§8

### ディレクトリ(ハーネスのもの)

プロジェクト固有のもの(ソース、`docs/hw/` など)は README に書く。

| 場所 | 中身 |
|---|---|
| [`AGENTS.md`](../AGENTS.md) | エージェントの入口(`CLAUDE.md` はこれを参照) |
| [`docs/workflow.md`](workflow.md) | 作法の正本(この文書) |
| [`docs/procedures/`](procedures/) | 手順書(kickoff / start-phase / close-phase / task / open-pr / intake-requirement) |
| [`docs/brief.md`](brief.md) | 最初の要求 |
| [`docs/roadmap.md`](roadmap.md)、[`docs/status.md`](status.md) | 計画と現在地 |
| [`docs/deliverables.md`](deliverables.md) | 成果物定義(何を・どこに・いつ提供するか) |
| [`docs/prompts/`](prompts/)、[`docs/results/`](results/) | 契約と記録(`phaseXX`: フェーズ、`task-YYYYMMDD-<slug>`: フェーズ外作業) |
| [`docs/requirements/`](requirements/) | 要件(`REQ-xxx.md`。1 要件 1 ファイル) |
| [`docs/adr/`](adr/) | 設計判断 |
| [`docs/architecture/`](architecture/) | アーキテクチャ設計書(`book.yaml` の順に結合して PDF) |
| [`scripts/run.sh`](../scripts/run.sh) | 実行の唯一の窓口 |
| [`scripts/tasks/`](../scripts/tasks/) | タスク(`run.sh <task>` で呼ばれる) |
| [`scripts/lib/`](../scripts/lib/) | タスクの共通の関数(ビルダーコンテナの呼び出し `builder.sh` など) |
| [`scripts/backends/`](../scripts/backends/) | 実行先(バックエンド。§5「バックエンド」) |
| [`.github/workflows/ci.yml`](../.github/workflows/ci.yml)、[`.github/ci-areas`](../.github/ci-areas) | CI(ステップごとに `run.sh <task>`。並びは `ci.sh` と同じ)と、その領域(§5「CI の領域」) |
| [`.harness/`](../.harness/) | ハーネスのプロジェクトごとの設定(必須ファイルなど) |
| [`.vscode/tasks.json`](../.vscode/tasks.json) | VS Code から同じ `run.sh` を呼ぶ |
| [`facilitator/`](../facilitator/) | 進行役(人)専用。エージェントは読まない |
| [`contrib/`](../contrib/) | 個人の実行環境の設定例、ハーネスの導入の指示書の雛形 |
| `logs/` | 各タスクの最新の実行ログ(git 管理外) |
| `captures/` | 確認の証拠(git 管理外。残すものは `docs/` にコミット。§5「証拠の置き場」) |

---

## 1. フェーズの一周

```mermaid
flowchart TD
    intake["要求の受付(いつでも)<br/>docs/requirements/REQ-xxx.md = proposed"]
    start["start-phase<br/>取り込む REQ を選び、prompts/phaseXX.md を作成<br/>roadmap に prompt へのリンク → prompt の PR"]
    g1{{"人の承認<br/>(prompt の PR をマージ = 確定)"}}
    s0["Step 0: 調査・計画<br/>results/phaseXX.md に記録(Step ごとのマージ条件、大きければ分割案)→ PR"]
    g2{{"人の承認<br/>(Step 0 の PR をマージ = 承認)"}}
    impl["Step 1..N: 実装・検証<br/>Step 1 の PR の最初のコミットに承認の Addendum<br/>run.sh 経由、Step ごとに小さな PR → main"]
    close["close-phase<br/>results 確定、REQ 状態、status、roadmap に results へのリンク → close の PR"]

    intake -.-> start
    start --> g1 --> s0 --> g2 --> impl --> close
    impl -. "範囲変更は prompt 末尾に Addendum" .-> impl
    g2 -. "分割する場合: 子フェーズ phaseXXa の start-phase へ" .-> start
```

手順書: `docs/procedures/start-phase.md`(Step 0 の終え方と分割を含む)、`close-phase.md`、`open-pr.md`、`intake-requirement.md`。
フェーズに属さない作業は、下の「フェーズ外作業(task)」で同じ型を軽くして回す(`docs/procedures/task.md`)。
phase01 より前に 1 回だけ、`docs/procedures/kickoff.md` で brief・REQ・ADR・roadmap・status・成果物定義・設計書の骨格を作る(既存の資料があれば取り込む)。

フェーズは**計画と記録の単位**で、ブランチの単位ではない。main へは Step ごとの小さな PR で入れる(§7、§8)。

### マイルストーン・トラック・フェーズ
- **マイルストーン**(M1, M2, …): 順番に進む大きなまとまり。ゴールと完了条件を roadmap に書く。
  区切りで Release を切り、アーキテクチャ設計書の PDF をその版として添付する。
- **トラック**: 1 つのマイルストーンの中で並行する系統(例: software / hardware / enclosure)。
  並行作業がないマイルストーンでは使わない。
- **フェーズ**: 作業の単位。番号は**マイルストーンをまたいで通し**(`phase01`, `phase02`, …)。
  分割したら `phase03a`, `phase03b`(下の「フェーズの分割」)。番号は roadmap.md で予約し、prompt と results で同じ番号を使う。

### Step
- フェーズの中は Step で区切る。`Step 0: 調査・計画` と、承認後の `Step 1` 〜 `Step N`。
- 各 Step には **完了確認**(`scripts/run.sh <task>` が通る、など)と **マージ条件**(main を壊さずに入れる型。§8)を書く。
- **1 Step = 1 PR が基本**。Step を終えたら `docs/procedures/open-pr.md` で PR を出す。
  Step が目安(§7)より大きくなったら、Step の途中でもマージできる単位で PR にしてよい(PR 説明に「Step N の 1/2」と書く)。
- 承認は Step 0 の後だけ。それ以外に人の確認で止まる Step は、見出しに「(承認)」と付ける
  (例: 実機への書き込み、配線の変更を人に頼む Step)。それ以外の Step は止まらずに進めてよい。
- 進行中の Step は、PR(`gh pr list`)で分かるようにする(PR タイトルの `(phaseXX step N)`)。status.md には Step ごとの節を足さない。
  results の「PR」の表は Step ごとには書かず、close-phase でまとめて書く(§7「並行する PR の衝突を減らす」)。

### Step 0 の結果
- 調査結果・選択肢と推奨・作業計画は `docs/results/phaseXX.md` の「Step 0 の結果」に書く。
  作業計画には Step ごとに **マージ条件**を書く。§8 の型に当てはまらない Step は、分け方を見直す(結合が強すぎるサイン)。
  prompt は契約なので、調査結果を書き足さない(承認の要約だけを Addendum に書く)。

### フェーズの分割
最初はフェーズの作業量を見積もれないので、Step 0 の後に分割してよい(作業の途中で分かった場合も同じ)。
- **目安**: 承認後の Step が 6 つを超える、または別々に使える(別々に閉じられる)成果物が複数ある。
  分割は計画と記録を分けるためのもので、ブランチや PR の大きさとは関係しない(PR は分割してもしなくても Step ごと)。
- **親**: 最初の `phaseXX.md` は全体の傘として残す。末尾の Addendum「Step 0 の承認」に、子の範囲と REQ の割り振りを書く。
  親の results(`phaseXX.md`)には Step 0 の結果を書く。
- **子**: `phaseXXa.md`、`phaseXXb.md`。冒頭に親の prompt と親の results への参照を書き、親の Step 0 で決まったことは
  「前提・既知の事実」に書く。2 つ目以降の子は、前の子を閉じてから作る(見積もりが良くなるため)。
  results と close-phase は子ごと。
- **roadmap・REQ**: roadmap に子の行 `03a` / `03b` を追加する(親の行 `03` は prompt・results へのリンクを持ったまま残し、子がすべて done になったら done にする)。REQ の `phase:` は子の番号にする。ブランチ名の `XX` も子の番号にする(§7)。

### 確定
- prompt は **人が承認した時点で確定**する。承認前なら、コミット・push 済みでも本文を直してよい。
- 確定後の変更は Addendum だけ。results はフェーズを閉じた時点で確定する。

### 承認ゲート
- prompt の承認(確定)と、Step 0 の後の承認の 2 回。加えて「(承認)」と付けた Step。
- Step 0 の出力(調査結果、選択肢と推奨、作業計画、必要なら分割案)を人に提示して止まる。
- 人の返答(承認・修正指示)は prompt の Addendum に要約して残す。Step 0 の承認の Addendum は、Step 0 の PR のマージ後、
  次の PR(Step 1、分割したら最初の子の prompt)の最初のコミットに入れる(`docs/procedures/start-phase.md`)。

### Addendum(追記)
prompt 末尾に追記する。既存部分は書き換えない。

```markdown
## Addendum 2026-12-05
- 変更: ボタン長押しを対象外にする([REQ-007](../requirements/REQ-007.md) を次フェーズへ)
- 理由: 配線の空きが足りないため(octocat の回答、#12 のコメント、2026-12-05)
```

### フェーズ外作業(task)
roadmap のフェーズに属さない作業(ハーネスの改善、リポジトリの設定、単発の調査や保守)にも、契約と記録を残す。
フェーズと同じく「契約が先、作業が後」で進め、prompt と results の 2 ファイルを作る。手順書は `docs/procedures/task.md`。

- **契約を作る作業**: 次のどれかに当たるもの。当たらない小さな修正(誤字、リンク切れなど)は PR だけでよい。
  - ハーネス(作法・手順書・テンプレート・run.sh・check・CI)の振る舞いを変える
  - 外部に影響する(依存の追加、リポジトリの設定、外部サービスの利用)
  - 2 つ以上の PR にまたがる

  製品の機能はフェーズ外作業にしない(REQ にしてフェーズで扱う)。
- **ID**: `task-YYYYMMDD-<slug>`。日付は prompt を作った日、slug は英小文字・数字・`-`。
  連番にしないのは、並行する PR で番号が重ならないようにするため(§7「並行する PR の衝突を減らす」)。
- **ファイル**: フェーズと同じディレクトリに、ID をファイル名にして置く。
  `docs/prompts/task-YYYYMMDD-<slug>.md`、`docs/results/task-YYYYMMDD-<slug>.md`。
  テンプレートは `docs/prompts/_template-task.md`、`docs/results/_template-task.md`。確定と Addendum の決まりはフェーズと同じ。
- **ハーネスの改善**: roadmap の表の「種類」を `ハーネス` にする。ハーネスの変更そのものは `harness-change/<slug>` で main に入れる(§7「ブランチの役割」)。
- **承認ゲート**: prompt の PR のマージ(確定)が承認。Step 0 は既定では置かない。
  調べてから決めることがある場合だけ prompt に Step 0 を書き、フェーズと同じく Step 0 の PR のマージを承認とする。
- **roadmap**: 「フェーズ外作業」の表に 1 行を足し、種類を書き、ID の脇に prompt と results へのリンクを付ける(§2「roadmap.md」)。
  U-番号の課題から始めたら、出所にその U-番号を書き、閉じるときに U の行をクローズして task の ID を書く。
- **status.md**: prompt の確定時と、閉じたときに節を足す(§2「status.md」)。
- **close**: 基本は作業の PR と別の PR で閉じる。種類がハーネスでなく、作業が 1 PR で、マージ後に確かめることがない task は、
  作業の PR に close を含めてよい(`docs/procedures/task.md`「作業の PR に close を含める場合」)。

---

## 2. 文書の4分類と更新ルール

| 種類 | 場所 | いつ更新 | 書き換え |
|---|---|---|---|
| 要求(何を・なぜ) | [`docs/brief.md`](brief.md), [`docs/requirements/`](requirements/) | いつでも | 状態・内容とも更新可(履歴は本文末に追記) |
| 設計(今どうなっているか。常に「現在の正」で PDF の元) | [`docs/architecture/`](architecture/), [`docs/adr/`](adr/), `docs/hw/` | 必要時(フェーズと非同期でよい) | architecture/hw は更新可。ADR は置き換え時に新 ADR |
| 経過記録(何をしたか) | [`docs/prompts/`](prompts/), [`docs/results/`](results/) | フェーズ・フェーズ外作業の開始・終了時 | 確定後は不可(追記のみ) |
| 運用状態(計画と現在地、何をいつ成果物として出すか) | [`docs/roadmap.md`](roadmap.md), [`docs/status.md`](status.md), [`docs/deliverables.md`](deliverables.md) | フェーズ境界・随時 | roadmap・deliverables は更新可。status は節を末尾に足し、過去の節は書き換えない |

要求・設計・実装はずれていて当たり前。**禁止せず、見えるようにする**(ずれは roadmap の「フェーズ未割当の課題」に積む)。
`docs/hw/` はハードウェアを扱うプロジェクトのとき(§4「ハードウェア文書」)。

### README.md
- **README はプロジェクトのもの**(ハーネスのファイルではない)。製品の説明(何か、今の姿、試し方)と、[`AGENTS.md`](../AGENTS.md)・この文書へのリンクを置く。
- ハーネスの説明(文書の分類、実行の窓口、ディレクトリの構成)は README に書かず、この文書の該当する節(§0、§2、§5)にリンクする。
  ハーネスを持ち出したり更新したりしても、README が変わらずに済むようにするため。
- README に何を載せ、いつ更新するかは、プロジェクトが `docs/deliverables.md` に書く(下の「deliverables.md」)。

### roadmap.md
- マイルストーンごとにゴールと完了条件、その下にフェーズを並べる。
- フェーズごとに **目的1行と対象 REQ の ID だけ**を書く(トラックがあれば列で示す)。要件本文は書かない。
- 状態: `planned` / `in-progress` / `done` / `dropped`。
- **Phase 列の番号の脇に、prompt と results へのリンクを、できた時点で付ける**:
  ```markdown
  | 01 [prompt](prompts/phase01.md) [results](results/phase01.md) | 開発基盤: ... | ... | done |
  ```
  - prompt のリンクは start-phase で prompt を作ったとき、results のリンクは results を作ったとき
    (Step 0 の結果を書いたとき、または close-phase)に付ける。
  - 分割した親の行(`01`)は親の prompt・results に、子の行(`01a`)は子のものにリンクする。
  - `scripts/run.sh check` が、ファイルがあるのにリンクがないもの、リンク先が無いものをエラーにする。
- フェーズの後、「フェーズ未割当の課題」の前に **「フェーズ外作業」** の表を置く(最初の task を作るときに足す。§1「フェーズ外作業」)。
  ID の脇のリンクと状態はフェーズの行と同じ。check も同じく検査する。
  「種類」は `ハーネス` / `設定` / `調査` / `保守` / `その他`。
  ```markdown
  | ID | 種類 | 目的 | 出所 | 状態 |
  |---|---|---|---|---|
  | task-20261205-offphase-work [prompt](prompts/task-20261205-offphase-work.md) [results](results/task-20261205-offphase-work.md) | ハーネス | ... | U-15 | done |
  ```
  - プロジェクトで列を足すときは「状態」より前に足す(check は最後の列を状態として読む)。
- 末尾に **「フェーズ未割当の課題」** の表(`| # | 課題 | 出所 | 温度感 |`)を置く。
  - フェーズに割り当てていない課題、作業中に見つけたずれ(要件・設計・実装の不一致、文書の未反映)、未確定事項、ハーネスの改善候補を `U-<番号>` で積む。
  - 番号は最大番号 + 1。並行する PR で同じ番号を取ったら、**後からマージする側が rebase のときに振り直す**
    (マージされていない番号は確定していないので振り直してよい。§7「並行する PR の衝突を減らす」)。
  - マージされた番号は振り直さない。クローズした課題は行を消さず、取り消し線と経緯(日付・どのフェーズで・何をしたか)を残す。
    フェーズに移したときも同じく取り消し線で「➡ phaseXX へ移した」と書く。
  - 「出所」は見つけた場所(results、REQ、ADR、PR など)。「温度感」はいつまでに・何の前に扱うか。

### REQ-ID はリンクで書く
- `docs/roadmap.md`、`docs/prompts/`・`docs/results/` の `phase*.md` と `task-*.md` では、REQ-ID を要件ファイルへのリンクで書く。
  roadmap からは `[REQ-101](requirements/REQ-101.md)`、prompts / results からは `[REQ-101](../requirements/REQ-101.md)`。
- 範囲や省略(`REQ-101〜106`、`REQ-101, 102`)は使わず、1 件ずつリンクにする。
- `scripts/run.sh check` が、リンクになっていない REQ-ID と、リンク先が無いものをエラーにする。

### status.md
- 見出しは `# 現在地`。その下に **`## YYYY-MM-DD 時点(<出来事>)` の節を、末尾に足していく**(例: `## 2026-12-05 時点(phase03 完了)`)。
- **日付ごとの節は当時のスナップショットで、書き換えない**(誤りは新しい節で訂正する)。最新の現在地は末尾の節。
- 節を足すとき: フェーズを始めたとき(prompt の確定)、Step 0 が承認されたとき、フェーズを閉じたとき、
  フェーズ外作業を始めたとき・閉じたとき、計画が変わったとき・ブロッカーが生じたとき。**PR ごと・Step ごとには足さない**(進み具合は PR で分かる)。
- 節の中身(箇条書き。詳細は results に任せて、要点だけ):
  ```markdown
  ## 2026-12-05 時点(phase03 完了)

  - **phase03(<目的>)完了**。詳細は `docs/results/phase03.md`。
    - <できるようになったこと。数値や判断の要点>
    - 確かめ: <何で確かめたか>
    - 持ち越し: <残したこと>。新しい課題 U-<番号>(roadmap の「フェーズ未割当の課題」)
    - 次: <次にやること>
  ```
- ずれ・未確定事項・改善候補は status.md ではなく roadmap の「フェーズ未割当の課題」に積む。
  取り込み待ちの REQ(proposed)は `scripts/run.sh check` の集計で分かる。オープン中の PR は `gh pr list` で分かる。
- **コールドスタートテスト**: 新しいセッションが AGENTS.md、status.md の末尾の節、オープン中の PR だけで次の作業を始められること。

### deliverables.md(成果物定義)
- このプロジェクトが、何を成果物として、どこに・いつ提供(更新)し、どう確かめるかを書く。**何が成果物かはプロジェクトが決める**(ハーネスは決めない)。
  例: README の製品紹介(写真・画面・今できること)、ユーザーマニュアル、組み立てガイド、リリース(バイナリ・文書)とそのタイミング。
- 段階的に作るプロジェクトでも、途中の今の姿が外から分かるようにする。提供・更新の時期は、フェーズの close やマイルストーンなど、いつ起きるかが分かる形で書く。
- **どのプロジェクトでも必須**(`scripts/run.sh check` が有無を検査する)。成果物が無いなら、表の代わりに「無し」と理由を書く。
  必須にするのは、何を成果物にするかの判断を必ず通すため。
- 読むとき:
  - start-phase で prompt を作るとき: このフェーズで更新が要る成果物を Step に入れる(無ければ prompt の「成果物の更新」に「なし」)。
  - close-phase: 更新すべき成果物を更新したかを確かめ、results の「成果物の更新」に書く(更新が無ければ「変更なし」)。
- キックオフ直後は骨組み(ハーネスの形)。埋めていない箇所には `<!-- 未記入 -->` の印を置き、印が残っている間は `scripts/run.sh check` が**警告**を出す
  (エラーにしないのは、骨組みのまま main に入れられるようにするため)。埋めたら印を消す。
- 決めた・変えたときは、末尾の「決めた経緯」に、ユーザー名と根拠と日付を書き足す(下の「人の書き方」)。

### 人の書き方
文書の「人」には 3 つの用法がある。誰が依頼・回答・判断・承認したかを記録から分かるように、用法で書き分ける。

| 用法 | 例 | 書き方 |
|---|---|---|
| A. 役割(規範) | 「マージは人」「人の承認を取る」(AGENTS.md、この文書、手順書、テンプレート) | 「人」のまま |
| B. 起きたことの記録 | prompt の Addendum、results、status、REQ の `source:` での回答・同意・判断・承認・依頼 | GitHub のユーザー名と根拠と日付 |
| C. これからの依頼 | status の「次:」、Step 0 の計画、results の確認手順 | 決まっていればユーザー名、決まっていなければ「人」 |

- B の形: `(octocat の回答、#12 のコメント、2026-12-05)`、`(octocat が #12 をマージ、2026-12-05)`、`(octocat の依頼、会話、2026-12-05)`。
  根拠は PR・コメント・マージ・会話のどれか。一人のプロジェクトでも同じく書く(人数で書き方を切り替えない)。
- ユーザー名に `@` を付けない。ファイルの中の `@login` はリンクにも通知にもならず、PR の説明やコメントに写すと通知されるため。
  PR の説明でも同じ書き方にする。通知したいときだけ、PR のコメントで `@login` と書く。
- ユーザー名の取り方:
  - PR・コメント・マージ: `gh pr view <番号> --json mergedBy,comments,reviews` などで、書いた人・マージした人を読む。
  - 会話: エージェントを操作している人。`gh api user -q .login` で確かめる。
  - 分からないとき(同じ端末を複数の人が使うなど)は推定で書かず、`人(不明)` と書いて確認する。
- 過去の記録(確定した prompt・results、status の過去の節、REQ の既存の `source:`)は書き換えない。

---

## 3. 要件管理

### 1要件1ファイル
`docs/requirements/REQ-001.md` から連番。テンプレートは `docs/requirements/_template.md`。

### 状態
```
proposed → accepted → planned → implemented → verified
                     ↘ rejected     (どこからでも) → changed / superseded
```
- `proposed`: 受付済み・未判断。**誰でもいつでも追加してよい**。
- `accepted`: やると決めた。まだフェーズ未割当。
- `planned`: 特定フェーズに割り当て済み(`phase:` を記入)。
- `implemented`: 実装済み(根拠となる変更・テストがある)。
- `verified`: 受け入れ基準を満たすことを確認済み(テスト名や確認手順を記入)。
- `changed`: 内容が変わった。本文末に変更履歴を書き、影響箇所を洗い出す。
- `superseded`: 別 REQ に置き換え(`superseded_by:` を記入)。
- `rejected`: やらないと決めた(理由を記入)。

### 入口は2つ
- **上から**: 人の要求、変更カード、brief の具体化。
- **下から**: 実装・調査中の気づき。results の「新規提案 REQ」に書き、`proposed` で登録する。

### 未確定事項
曖昧なまま始まるプロジェクトなので、各 REQ に「未確定事項」欄を必ず持つ。空にできたら確定。

### トレーサビリティ
- テスト名・テストファイルに REQ ID を含める(例: `test_req012_rain_alert`)。
- 設計書の各ファイル先頭に `reqs:` を書く。
- REQ・設計書・テスト・results を突き合わせる仕組み(スクリプト)を作る(roadmap 参照)。
  CI では **失敗ではなく警告** として出す(ずれは前提なので)。

---

## 4. アーキテクチャ設計書と PDF

- `docs/architecture/` は分割した Markdown。結合順は `docs/architecture/book.yaml`。
- 各ファイル先頭の属性:
  ```yaml
  ---
  reqs: [REQ-003, REQ-008]
  state: draft        # draft / agreed / implemented
  ---
  ```
- 自動生成の章(要求一覧、トレーサビリティ、回路図、画面スナップショット)は、生成スクリプトが
  `build/doc/` に出力し、PDF 化のときに差し込む。手で編集しない。
- PDF には生成日時・git ハッシュ・REQ の状態集計を入れる。draft の章には「未確定」の印を付ける。
- PR ごとに CI の artifact、マイルストーンの区切り(タグ)で Release に添付する。
  未完成の章が main に入るのは前提(draft の印で区別する)。

### ADR
- `docs/adr/0001-xxxx.md` から連番。テンプレートは `docs/adr/_template.md`。
- 判断を覆すときは古い ADR を書き換えず、新しい ADR で `supersedes:` を書く。

### ハードウェア文書(`docs/hw/`)
- **電気的な接続の正は KiCad の回路図**(`docs/hw/kicad/`)。ERC と PDF/SVG 出力は CI で行う。
- `wiring.md` は**ブレッドボード上の物理的な配置**(どの穴に挿すか)の記録。回路図と食い違ったら回路図が正。
- 写真から読み取った内容は「推定」と「確認済み」を区別する。
- 写真は `docs/hw/photos/YYYY-MM-DD-NN-<内容>.jpg`。
  撮影は「部品あり」「主要モジュールを外した状態」「配線のみ」の組で撮ると読み取りやすい。

---

## 5. 実行の窓口 `scripts/run.sh`

### 使い方
```sh
scripts/run.sh list            # タスク一覧
scripts/run.sh <task> [args]   # 実行。ログは logs/<task>.log
scripts/run.sh check           # 文書・要件の整合チェック
scripts/run.sh ci              # CI と同じ
scripts/run.sh builder-info    # ビルダーコンテナの確認
```
- ログは必ず `logs/<task>.log` に出る。エージェントはこれを読む。
- 確認の証拠は `captures/<名前>/` に残す(タスクには `CAPTURE_DIR` が渡る。下の「証拠の置き場」)。
- 実行先は `RUN_BACKEND` で切り替える(下の「バックエンド」)。VS Code からは [`.vscode/tasks.json`](../.vscode/tasks.json) 経由で同じ `run.sh` を呼ぶ。

### 規約
- タスクは `scripts/tasks/<task>.sh`。1行目のコメント `# desc: ...` が一覧に出る。
- タスクは **標準出力にすべてを出し、終了コードで成否を返す**。ログ保存は run.sh が行う。
- 常駐タスク(シミュレータ、モニタ等)はファイル名を `<task>.daemon.sh` にする。
  `direct` バックエンドではバックグラウンドで起動し、PID を `logs/<task>.pid` に書く(`herdr` ではタスク名のペインで前面に動かし、同じく PID を書く)。
  停止はどちらも `scripts/run.sh stop <task>`。
- `.env.local` の値より、コマンドラインで渡した環境変数(例: `RUN_BACKEND=direct scripts/run.sh ci`)が優先される。
- 人が手で実行する場合も run.sh を経由する(エージェントがログを読めるように)。
- CI(`.github/workflows/ci.yml`)の各ステップは `scripts/run.sh <task>` にし、並びは `scripts/tasks/ci.sh` の `steps` と同じにする。
  手元では `scripts/run.sh ci` が同じ並びで実行するので、**手元で `run.sh ci` が通れば CI も通る**。
  ステップを分けるのは、GitHub Actions の履歴でどこで落ちたか・何分かかったかを見えるようにし、ステップごとの `if:` やキャッシュを使えるようにするため。
  並びの一致は `scripts/run.sh check` が検査する(ずれるとエラー)。ci.yml は `workflow_call` でほかの workflow からも呼べる。
- CI のジョブは **領域(下の「CI の領域」)ごと**に分ける: `areas`(変更のあった領域を出す)→ `check` と各領域のジョブ(例: `program`、`doc`)。
  PR の画面にジョブごとのチェックが並び、run の Summary にジョブのつながりの図が出るので、どこで落ちたか・何分かかったかが一目で分かる。
  変更のない領域のジョブは skipped になる(GitHub は skipped のジョブを必須チェックの成功として扱う)。
  ジョブの中ではステップを `scripts/run.sh <task>` に分ける。ジョブごとに準備(checkout、イメージの取得)が要るので、
  **同じ大きなイメージ(ビルダー)を使うタスクは同じジョブに入れる**。ジョブの間で成果物を受け渡さずに済むよう、領域を分ける。

### ディレクトリの置き方
- 最上位には、役割ごとのディレクトリを置く。**プロジェクトのソース(ビルドされるもの)は `src/` の下**にまとめる(例: `src/core/`、`src/firmware/`)。
- 文書は `docs/`、タスクと共通の関数は `scripts/`、コンテナの定義は `docker/`、CI は `.github/`。
- ハーネスに対するプロジェクトごとの設定は `.harness/` に置く(ハーネスのスクリプトを書き換えずに済むようにするため)。
  - `.harness/required-files`: プロジェクトで必須にするファイル(1 行に 1 つ)。`scripts/run.sh check` が、ハーネスの必須ファイルに加えて検査する。
- 置き方を揃えるのは、人が迷わないためと、CI の領域(下)をパスの先頭だけで決められるようにするため。
- **並べるものは 1 項目 1 行にする**: ビルドのソースの一覧(CMake など)、依存・統合するリポジトリの一覧、`book.yaml` の章、
  `.github/ci-areas` のパス、`ci.sh` の `steps` など。項目を足す変更が、既存の行を変えずに行を足すだけで済むようにする
  (並行する PR が同じ行を変えて衝突しないため。§7「並行する PR の衝突を減らす」)。

### CI の領域(変更箇所でステップを絞る)
- PR の CI は、変更のあった**領域**のステップだけを走らせる。文書だけの PR でファームウェアのビルドを待たないため。
  main への push・ほかの workflow からの呼び出し(Release)・手動実行では、全部を走らせる(main は常に全部が通る状態を保つ)。
- 領域とパスは `.github/ci-areas` に書く(`<領域> <パス>` を 1 行に 1 つ。パスは先頭一致)。`all` に当たるパス(既定は `.github/` と `scripts/`)が変わると全領域を走らせる。
  ある領域の出力が別の領域のパスを読むなら、そのパスも両方に書く(例: 設計書がソースのテスト名や画面を読むなら、`doc` にも `src/` を書く)。
- ci.yml の最初のジョブ `areas` で `scripts/lib/ci_areas.sh` を動かし、領域を job の outputs に出す。各領域のジョブは `needs: areas` と
  `if: needs.areas.outputs.<領域> == 'true'` を付ける。`check` のジョブは常に走らせる。
  ci.yml が参照する領域が `.github/ci-areas` にあるかは `scripts/run.sh check` が検査する。
- 最後に **`checkpoint` のジョブ**を置き、**マージ条件(必須チェック)にはこれだけを指定する**。`if: always()` で全ジョブを待ち、
  `areas`・`check` は success、領域のジョブは success(その領域が変わっていなくて飛ばしたときだけ skipped も可)なら成功にする。
  ほかの結果(failure、cancelled、`areas` の失敗で後ろが skipped になった場合など)は失敗にする。各ジョブの結果は run の Summary に表で出す。
  ジョブを足したら、checkpoint の `needs` と判定の一覧にも足す(漏れは `scripts/run.sh check` がエラーにする)。
  ジョブ名や領域を変えても、必須チェックの設定(`checkpoint`)は変えずに済む。
- ワークフロー全体を `paths:` で飛ばさない。必須チェック(§7「リポジトリの設定」)のワークフローが走らないと、PR が待ちのまま止まる。
- 手元の `scripts/run.sh ci` は常に全部を走らせる(CI のステップの並びと同じ)。

### バックエンド(実行先)
環境変数 `RUN_BACKEND` で切り替える。リポジトリの作法は同じで、実行先だけが変わる。

| 値 | 動き | 想定 |
|---|---|---|
| `auto`(既定) | herdr の中(`HERDR_ENV=1` かつ `herdr` コマンドがある)なら `herdr`、それ以外は `direct` | 設定しなくてよい |
| `direct` | その場で実行し、ログをファイルにも出す | CI、VS Code tasks(`tasks.json` で明示) |
| `herdr` | `scripts/backends/herdr.sh` に委譲(herdr のペインで実行) | ターミナル派の個人環境 |

既定の `auto` により、herdr の中で人やエージェントが `scripts/run.sh <task>` を呼べば、設定なしでペインが使われる。
ハーネスを取り込んだどのプロジェクトでも同じ。herdr の中でもその場で実行したいときは `RUN_BACKEND=direct` を
付けるか `.env.local`(git 管理外)に書く。

#### herdr バックエンド
- herdr の中(`HERDR_ENV=1`)で動く。ペインの操作は `scripts/backends/hpane.sh`(kybotos の hpane.sh を移植したもの)。
  ペインはラベルで探し、なければ呼び出し元のペインと同じタブに分割で作る。
- ペインの中では `RUN_BACKEND=direct RUN_FOREGROUND=1 scripts/run.sh <task>` が動く。
  そのため、ログ・`# exit:` 行・`.env.local`・PID・`stop` は direct と同じ。
- 通常のタスクはペイン `run` で実行し、**完了を待って終了コードを返す**(上限は `HPANE_TIMEOUT_MS`、既定 30 分)。
  `run` が使用中(別の run.sh が実行中)なら、空いている `run-2`、`run-3` …(上限 `HPANE_RUN_MAX`、既定 4)を `run` の下に作って使う。
  使用中かどうかは herdr のワークスペースごとのロックファイルで判断する。すべて使用中なら `run` が空くまで待つ。
  人が run ペインに直接打ち込んだコマンドはロックの対象外なので、手で実行するときも `scripts/run.sh` を使う。
  エージェントは direct のときと同じように、戻ってきた終了コードと `logs/<task>.log` で判断すればよい。
- 常駐タスクはタスク名のペイン(`sim`、`monitor` など)で起動し、すぐに戻る。
- レイアウト(既定): プロンプトの下に `run`、その右に `sim`、その下に `monitor`。表にないペインは `run` の右。`run-2` 以降は `run` の下に積む。
  変えるときは `hpane.sh` 先頭の `ANCHOR_OF` / `DIRECTION_OF` / `ALL_LABELS` を直す(ハーネスの変更)。
- ペインは新しいシェルなので、呼び出し側で一時的に付けた環境変数は `RUN_PASS_ENV`(既定 `BUILDER_IMAGE BUILDER_DOCKER_OPTS CAPTURE_DIR`)に
  名前があるものだけが渡る。常に使う値は `.env.local` に書く。
- ペインの片付け: `scripts/backends/hpane.sh close-all`。herdr の外で `RUN_BACKEND=herdr` を明示したときはエラーで止まる(direct で実行し直す)。
- エージェントへ: 通常のタスクはペインで完了するまで run.sh が戻らない。長いタスク(ビルドなど)は、
  エージェントのコマンド実行の時間制限に注意する(バックグラウンド実行と完了通知が使えるなら、それを使う)。

### 証拠の置き場 `captures/`
- 確認の証拠(シリアルログ、画面のキャプチャ、写真・録画、計測の csv、実験で消したコードのパッチ、人に選んでもらう案の画像)は
  `captures/<名前>/` に置く。**git 管理外**(`.gitignore`)。`git status` に出ないことを確認する。
- `<名前>` は既定でタスク名。run.sh がタスクに `CAPTURE_DIR`(既定 `captures/<task>`)を渡す。
  フェーズごとに分けたいときは `CAPTURE_DIR=captures/phase01a/flash scripts/run.sh flash` のように上書きする。
  使うタスクは `mkdir -p "$CAPTURE_DIR"` してから書く。
- `logs/` との違い: `logs/<task>.log` は各タスクの**最新の実行**(毎回上書き)。captures は**残す証拠**で、results から参照する。
- results には captures のパスを書く。ただし captures はコミットされないので、判断の根拠として残すべきものは
  close-phase で `docs/images/` か `docs/hw/photos/` にコミットする。
- **検証に使ったスクリプトは `scripts/` にコミットする**。captures が消えても、同じ数値を出し直せるようにする。
- CI は logs と一緒に captures も artifact にする。

### ビルダーコンテナ
- ツールチェーンはホストに入れず、Docker のビルダーコンテナで動かす(手元・CI とも同じイメージ)。
- タスクからは `source "$REPO_ROOT/scripts/lib/builder.sh"` して `in_builder <コマンド>` を使う。
- イメージは `BUILDER_IMAGE` で指定する。**既定値は `scripts/lib/builder.sh`、CI の値は `.github/workflows/ci.yml` の `env`** にある
  (この文書には値を書かない。イメージの選択はフェーズで決めて ADR に残すので、文書に書くとハーネスの側が古くなる)。
  - 変えるときは builder.sh と ci.yml を揃えて変え、ADR を書く。
  - 手元だけで試すときは `.env.local` に書く(コミットしない)。
- `scripts/run.sh builder-info` でイメージの取得とバージョン確認ができる。
- QEMU など追加ツールがイメージにない場合、イメージを拡張するかタスク内で導入するかは ADR で決める。

---

## 6. エディタ・エージェントごとの差

| | Copilot CLI | VS Code (Copilot) | Claude Code |
|---|---|---|---|
| 入口 | `AGENTS.md`(`CLAUDE.md` も読む) | `AGENTS.md` | `CLAUDE.md` → `@AGENTS.md` |
| 手順書 | `docs/procedures/`(AGENTS.md の表から) | 同左 | 同左 |
| 実行 | run.sh(herdr 可) | run.sh(tasks.json から) | run.sh(herdr 可) |

手順は skills などのエージェント固有の形式にせず、普通の文書(`docs/procedures/`)として書く。
どのエージェントでも、人が読んでも同じ手順になるようにするため。

個人の追加指示(例: herdr のペイン運用)はリポジトリに入れず、
`contrib/personal-instructions/` の例を参考に各自の場所に置く。

---

## 7. Git

### 基本
- **main は常に `scripts/run.sh ci` が通る**。main へは PR でだけ入れる(直接 push しない)。
- **PR は小さく、短命に**。1 Step = 1 PR が基本。目安は差分 400 行程度まで(生成物・lock ファイル・画像は数えない)、
  ブランチの寿命は 1〜2 日。目安を超えそうなら、その時点でマージできる単位に切って PR を出す。
- フェーズ全体のブランチは作らない。フェーズは計画と記録の単位で、ブランチは PR ごと。
- 作業ブランチは main に rebase して追従する(main を作業ブランチにマージしない)。rebase 後の push は `git push --force-with-lease`。
- コミットメッセージは英語。PR のタイトルは英語(squash で main のコミットメッセージになる)、説明は英語の節のあとに同じ内容の日本語の節(形は `docs/procedures/open-pr.md`)。
- 秘密情報(Wi-Fi パスワード、API トークン)はコミットしない。`.env.local` か CI の secrets を使う。

### ブランチ名

`XX` はフェーズ番号(子フェーズは `01c` のように子の番号)。

| 用途 | ブランチ | base | 中身 |
|---|---|---|---|
| キックオフ | `kickoff/<slug>` | main | brief、REQ、ADR、設計書の骨格、roadmap、status(kickoff。phase01 より前) |
| prompt | `pXX/prompt` | main | prompt、roadmap・status・REQ の更新(start-phase) |
| Step 0 | `pXX/s0-<slug>` | main | Step 0 の results、調査用のスクリプト |
| Step N | `pXX/sN-<slug>` | main(積むときは前の PR のブランチ) | その Step の実装・テスト・文書。Step 内で分けたら slug を変える。Step 1 は最初のコミットに Step 0 の承認の Addendum |
| close | `pXX/close` | main | close-phase の更新 |
| フェーズ外作業 | `t/<slug>/prompt`、`t/<slug>/<作業の slug>`、`t/<slug>/close` | main | task の prompt、作業(ハーネス以外)、results(§1「フェーズ外作業」。`<slug>` は ID の slug) |
| ハーネス | `harness-change/<slug>` | main | ハーネスの変更(下の「ブランチの役割」) |

### PR の作り方とマージ
- **作るのはエージェント**(`docs/procedures/open-pr.md`)。**マージするのは人**。エージェントはマージしない。
- 承認ゲートは PR のマージで表す。
  - prompt の PR のマージ = prompt の確定。
  - Step 0 の PR のマージ = Step 0 の承認(修正の指示はマージ前に同じ PR に反映する。承認の Addendum は次の PR に入れる)。
  - 「(承認)」の Step は、人の確認を取ってから PR にする。
- マージ方式:
  - **作業ブランチ・`harness-change/*` → main は Squash merge**。1 PR が main の 1 コミットになり、revert と bisect が楽。
- マージ後のブランチは消す(GitHub の自動削除を使う)。
- マージを待たせない。PR が溜まると、結局ブランチが長くなる。目安: CI が通った PR はその日のうちにマージかコメント。

### 並行する PR の衝突を減らす
並行する PR は、マージ方式に関係なく、同じ行を変えると衝突する。衝突しやすい場所を、作法の側で避ける。
- **フェーズの記録に PR 番号を書き戻さない**。results の「PR」の表は close-phase でまとめて書く
  (材料は `gh pr list --state merged --search "phaseXX in:title"`。そのため PR タイトルに `(phaseXX step N)` を必ず付ける)。
  PR 番号を書くためだけのコミットは作らない。フェーズ外作業も同じ(PR タイトルに `(task-YYYYMMDD-<slug>)` を付け、閉じるときにまとめて書く)。
- **並べるものは 1 項目 1 行**(§5「ディレクトリの置き方」)。
- **roadmap の課題番号(U-番号)が重なったら、後からマージする側が振り直す**(§2「roadmap.md」)。
  番号を取った PR は早めにマージしてもらう。
- status.md の節はフェーズの境界でだけ足す(§2「status.md」)ので、Step の PR どうしでは衝突しない。
- それでも衝突したら、後からマージする側が main に rebase して解決する(作業ブランチに main をマージしない)。

### 積む(stack)は 1 段まで
- 次の作業が未マージの PR に依存しないなら、main から新しいブランチで続ける(これが基本)。
- 依存するときだけ、その PR のブランチの上に **1 段だけ**積んでよい。PR の base は前のブランチにする。
- 2 段目が必要になったら止まり、人にマージを頼む。
  よく起きるなら、依存しない順序に計画し直す(§8)。
- 前の PR が squash でマージされたら、積んだブランチを付け替える:
  ```sh
  git fetch origin
  git rebase --onto origin/main <前のブランチ> <自分のブランチ>   # <前のブランチ> はマージ前の先端を指したままのローカルブランチ
  git push --force-with-lease
  ```
  PR の base は、前のブランチが消えると GitHub が main に付け替える(付け替わらなければ `gh pr edit --base main`)。

### ブランチの役割

**main と短命の作業ブランチだけ**で進める。ハーネスの変更も main への普通の PR にする。

| ブランチ | 中身 | 取り込む向き |
|---|---|---|
| `main` | プロジェクトの本線。PR・CI・Release の基準 | → 作業ブランチ(切る・rebase の土台) |
| `pXX/...`、`t/...` | 1 つの PR 分の作業 | main に **rebase** して追従する(main をマージしない)。→ main(PR、squash) |
| `harness-change/<slug>` | ハーネスの 1 つの変更。main から切る | → main(PR、squash) |

- **ハーネスの変更は `harness-change/<slug>` で行う**。タイトル(= コミットメッセージ)は `harness:` で始める。
  フェーズの作業ブランチでは直さない(ハーネスの変更とフェーズの成果物を 1 つの PR に混ぜない)。
  フェーズの作業中に気づいた場合は、`git worktree add -b harness-change/<slug> ../<repo>-harness origin/main`
  で別のディレクトリに開いて直し、マージされたら作業ブランチを main に rebase する。
- ハーネスの変更には、プロジェクト固有の内容(REQ、U-番号、このプロジェクトのファイル名など)を混ぜない。例は汎用に書く
  (ハーネスをほかのプロジェクトに持ち出すときに、そのまま使えるようにするため)。

### リポジトリの設定(人が一度だけ行う)
- Pull Requests: 「Allow squash merging」と「Allow merge commits」を有効、「Allow rebase merging」は無効。
  「Automatically delete head branches」を有効。
- Branch protection(または ruleset)を `main`(ほかに保護するブランチがあればそれにも)に: PR を必須にし、CI の **`checkpoint` のジョブ**の成功を必須にする(§5「CI の領域」)。
- 設定が上と同じかは `scripts/run.sh repo-settings` で確かめる(`gh` を使う。読むだけで変更しない。違いは警告で出す。CI には入れない)。
  設定が違うと、積んだ PR の base が付け替わらずに main に入らない、といった事故になる。リポジトリを作ったときと、PR の動きがおかしいときに実行する。

---

## 8. main を壊さずに小さく入れる

**main を壊さない ≠ main の動作を変えない**。PR の時点で main が CI を通り、一貫していればよい。
動作が変わる PR は、その PR の中で完結していればよい。完結しない途中の作業は、**main から到達できない形**で入れる。

### マージ条件の型
prompt の各 Step と Step 0 の作業計画に、次のどれで main に入れるかを「マージ条件」として書く。

| 型 | やり方 | 例 |
|---|---|---|
| 追加のみ | 新しいモジュール・関数・型を足し、テストからだけ呼ぶ。既存コードからの呼び出し・初期化への組み込みは、最後の小さな PR で行う | 表示ドライバを足すが `app_main` からはまだ呼ばない |
| 無効の裏 | ビルド設定(CMake の option、Kconfig、`#if`)や実行時の設定の裏に置き、既定は無効。CI では有効にしたビルドも通す | `CONFIG_KB_CLOUD_SYNC`(既定 n) |
| 差し替え | 既存の実装を置き換えるとき。1) インターフェースを挟んで既存実装をその裏に移す(動作は変わらない)→ 2) 新しい実装を足す → 3) 切り替える → 4) 古い実装を消す。それぞれ別の PR | 時刻の取得を RTC から NTP に |
| 段階変更 | データ形式・保存形式・API・メッセージを変えるとき。1) 新旧の両方を受け付ける → 2) 使う側を移す → 3) 旧形式を消す | 保存データの版上げ、デバイスとクラウドのメッセージ |
| 機械的変更 | リネーム・移動・フォーマット。中身の変更と混ぜず、単独の PR にする。差分の目安の例外。PR 説明に再現のコマンドを書く | ディレクトリ構成の変更 |
| 動作変更 | その PR の中で完結し、テストや確認手順で新しい動作を示せる | ボタンで「済み」にできる |
| 文書のみ | prompt、results、設計書、ADR | close-phase |

- 保存データやデバイスとクラウドのように**同時に更新できないもの**では、段階変更が必須。
- **準備のリファクタは先に単独の PR にする**(変更しやすくしてから、簡単な変更をする)。
- **計画の時点で決める**。作業の途中で切れ目を探すのは難しい。型に当てはまらない Step は、分け方を見直す。
- **未接続・無効のまま放置しない**。接続・有効化(または削除)の PR を計画に含める。
  フェーズを閉じる時点で残っていれば、results に書き、roadmap の「フェーズ未割当の課題」に積む。
