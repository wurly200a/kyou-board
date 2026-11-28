# 開発の作法(workflow)

この文書が作法の正本です。`AGENTS.md` は入口と原則だけを持ち、細部はここを参照します。

---

## 1. フェーズの一周

```mermaid
flowchart TD
    intake["要求の受付(いつでも)<br/>docs/requirements/REQ-xxx.md = proposed"]
    start["start-phase<br/>取り込む REQ を選び、prompts/phaseXX.md を作成<br/>roadmap に prompt へのリンク"]
    g1{{"人の承認<br/>(prompt 確定・コミット)"}}
    s0["Step 0: 調査・計画<br/>results/phaseXX.md に記録(大きければ分割案)"]
    g2{{"人の承認<br/>(Addendum に要約)"}}
    impl["Step 1..N: 実装・検証<br/>run.sh 経由、1 Step 1 コミット以上"]
    close["close-phase<br/>results 確定、REQ 状態、status、roadmap に results へのリンク"]

    intake -.-> start
    start --> g1 --> s0 --> g2 --> impl --> close
    impl -. "範囲変更は prompt 末尾に Addendum" .-> impl
    g2 -. "分割する場合: 子フェーズ phaseXXa の start-phase へ" .-> start
```

手順書: `docs/procedures/start-phase.md`(Step 0 の終え方と分割を含む)、`close-phase.md`、`intake-requirement.md`。

### マイルストーン・トラック・フェーズ
- **マイルストーン**(M1, M2, …): 順番に進む大きなまとまり。ゴールと完了条件を roadmap に書く。
  区切りで Release を切り、アーキテクチャ設計書の PDF をその版として添付する。
- **トラック**: 1 つのマイルストーンの中で並行する系統(例: software / hardware / enclosure)。
  並行作業がないマイルストーンでは使わない。
- **フェーズ**: 作業の単位。番号は**マイルストーンをまたいで通し**(`phase01`, `phase02`, …)。
  分割したら `phase03a`, `phase03b`(下の「フェーズの分割」)。番号は roadmap.md で予約し、prompt と results で同じ番号を使う。

### Step
- フェーズの中は Step で区切る。`Step 0: 調査・計画` と、承認後の `Step 1` 〜 `Step N`。
- 各 Step には **完了確認**(`scripts/run.sh <task>` が通る、など)を書く。Step を終えたら 1 回以上コミットする。
- 承認は Step 0 の後だけ。それ以外に人の確認で止まる Step は、見出しに「(承認)」と付ける
  (例: 実機への書き込み、配線の変更を人に頼む Step)。それ以外の Step は止まらずに進めてよい。
- `docs/status.md` の「段階」には今の Step を書く(例: `Step 2 / 4 実施中`)。セッションをまたいで再開するため。

### Step 0 の結果
- 調査結果・選択肢と推奨・作業計画は `docs/results/phaseXX.md` の「Step 0 の結果」に書く。
  prompt は契約なので、調査結果を書き足さない(承認の要約だけを Addendum に書く)。

### フェーズの分割
最初はフェーズの作業量を見積もれないので、Step 0 の後に分割してよい(作業の途中で分かった場合も同じ)。
- **目安**: 承認後の Step が 6 つを超える、または別々に使える(別々に PR にできる)成果物が複数ある。
- **親**: 最初の `phaseXX.md` は全体の傘として残す。末尾の Addendum「Step 0 の承認」に、子の範囲と REQ の割り振りを書く。
  親の results(`phaseXX.md`)には Step 0 の結果を書く。
- **子**: `phaseXXa.md`、`phaseXXb.md`。冒頭に親の prompt と親の results への参照を書き、親の Step 0 で決まったことは
  「前提・既知の事実」に書く。2 つ目以降の子は、前の子を閉じてから作る(見積もりが良くなるため)。
  results と close-phase は子ごと。
- **roadmap・REQ・ブランチ**: roadmap に子の行 `03a` / `03b` を追加する(親の行 `03` は prompt・results へのリンクを持ったまま残し、子がすべて done になったら done にする)。REQ の `phase:` は子の番号にする。ブランチも子ごと(`phase/03a-<slug>`)。

### 確定
- prompt は **人が承認した時点で確定**する。承認前なら、コミット・push 済みでも本文を直してよい。
- 確定後の変更は Addendum だけ。results はフェーズを閉じた時点で確定する。

### 承認ゲート
- prompt の承認(確定)と、Step 0 の後の承認の 2 回。加えて「(承認)」と付けた Step。
- Step 0 の出力(調査結果、選択肢と推奨、作業計画、必要なら分割案)を人に提示して止まる。
- 人の返答(承認・修正指示)は prompt の Addendum に要約して残す。

### Addendum(追記)
prompt 末尾に追記する。既存部分は書き換えない。

```markdown
## Addendum 2026-12-05
- 変更: ボタン長押しを対象外にする([REQ-007](../requirements/REQ-007.md) を次フェーズへ)
- 理由: 配線の空きが足りないため
```

---

## 2. 文書の4分類と更新ルール

| 種類 | 場所 | いつ更新 | 書き換え |
|---|---|---|---|
| 要求 | `docs/brief.md`, `docs/requirements/` | いつでも | 状態・内容とも更新可(履歴は本文末に追記) |
| 設計 | `docs/architecture/`, `docs/adr/`, `docs/hw/` | 必要時(フェーズと非同期でよい) | architecture/hw は更新可。ADR は置き換え時に新 ADR |
| 経過記録 | `docs/prompts/`, `docs/results/` | フェーズ開始・終了時 | 確定後は不可(追記のみ) |
| 運用状態 | `docs/roadmap.md`, `docs/status.md` | フェーズ境界・随時 | 更新可(status は常に「今」に上書き) |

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

### REQ-ID はリンクで書く
- `docs/roadmap.md`、`docs/prompts/phase*.md`、`docs/results/phase*.md` では、REQ-ID を要件ファイルへのリンクで書く。
  roadmap からは `[REQ-101](requirements/REQ-101.md)`、prompts / results からは `[REQ-101](../requirements/REQ-101.md)`。
- 範囲や省略(`REQ-101〜106`、`REQ-101, 102`)は使わず、1 件ずつリンクにする。
- `scripts/run.sh check` が、リンクになっていない REQ-ID と、リンク先が無いものをエラーにする。

### status.md
- 「今」だけを書く。過去の経緯は results に任せる。
- 必須欄: 現在フェーズと段階、次にやること、ブロッカー、取り込み待ち REQ、文書未反映リスト。
- **コールドスタートテスト**: 新しいセッションが AGENTS.md と status.md だけで次の作業を始められること。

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
scripts/run.sh ci              # CI と同じ
```

### 規約
- タスクは `scripts/tasks/<task>.sh`。1行目のコメント `# desc: ...` が一覧に出る。
- タスクは **標準出力にすべてを出し、終了コードで成否を返す**。ログ保存は run.sh が行う。
- 常駐タスク(シミュレータ、モニタ等)はファイル名を `<task>.daemon.sh` にする。
  `direct` バックエンドではバックグラウンドで起動し、PID を `logs/<task>.pid` に書く(`herdr` ではタスク名のペインで前面に動かし、同じく PID を書く)。
  停止はどちらも `scripts/run.sh stop <task>`。
- `.env.local` の値より、コマンドラインで渡した環境変数(例: `RUN_BACKEND=direct scripts/run.sh ci`)が優先される。
- 人が手で実行する場合も run.sh を経由する(エージェントがログを読めるように)。
- CI(`.github/workflows/ci.yml`)は `scripts/run.sh ci` を呼ぶだけにする。
  **手元で `run.sh ci` が通れば CI も通る**状態を保つ。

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
  エージェントは direct のときと同じように、戻ってきた終了コードと `logs/<task>.log` で判断すればよい。
- 常駐タスクはタスク名のペイン(`sim`、`monitor` など)で起動し、すぐに戻る。
- レイアウト(既定): プロンプトの下に `run`、その右に `sim`、その下に `monitor`。表にないペインは `run` の右。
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
- イメージは `BUILDER_IMAGE` で指定(既定: `ghcr.io/wurly200a/builder-esp32/esp-idf-v5.5`)。
  変更は `.env.local`(手元)と `.github/workflows/ci.yml` の `env`(CI)の両方で行う。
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

- 1フェーズ = 1ブランチ(`phase/XX-<slug>`、子フェーズは `phase/XXa-<slug>`)を推奨。prompt のコミットを最初に置く。
- phase ブランチは main に rebase して追従する(main を phase ブランチにマージしない)。rebase 後の push は `git push --force-with-lease`。
- コミットメッセージは英語。PR 説明は英語+日本語。
- 秘密情報(Wi-Fi パスワード、API トークン)はコミットしない。`.env.local` か CI の secrets を使う。

### ブランチの役割

```mermaid
flowchart LR
    H["harness<br/>キックオフの状態 + ハーネスの改善"]
    M["main<br/>本線(PR・CI・Release の基準)"]
    P["phase/XX-slug<br/>フェーズの作業"]
    H -- "merge" --> M
    M -- "rebase の土台<br/>(phase を main の先端に付け替える)" --> P
    P -- "PR" --> M
    M -. "取り込まない" .-x H
```

| ブランチ | 中身 | 取り込む向き |
|---|---|---|
| `harness` | キックオフの状態(brief、REQ、ADR、roadmap、設計書の骨格)と、ハーネス(作法・手順書・テンプレート・run.sh・check・CI)の改善 | → main |
| `main` | プロジェクトの本線。PR・CI・Release の基準 | harness をマージで取り込む。→ phase(rebase の土台) |
| `phase/XX-<slug>` | フェーズの作業 | main に **rebase** して追従する(main をマージしない)。→ main(PR) |

- **harness には、フェーズの成果物を入れない**(prompt・results・コード・REQ の状態の変化・status の更新)。
  harness だけを checkout すれば、phase01 から試運転をやり直せる状態を保つ。
- **ハーネスの変更は harness ブランチでコミットする**。メッセージは `harness:` で始める。
  フェーズの作業中に気づいた場合も、phase ブランチでは直さない。`git worktree add ../<repo>-harness harness` で
  別のディレクトリに開いて直し、harness → main(マージ)→ phase(main に rebase)の順に取り込む。
- フェーズの経験から出た改善でも、中身が「始める前に整っているべき作法」なら harness に入れてよい。
- **取り込みは harness → main の一方向**。main から harness へは取り込まない。両方で触るファイル(roadmap.md、status.md など)の
  衝突は main 側で解決し、harness 側はキックオフの内容のまま残す。
- タグ `kickoff-v0` は最初のキックオフ(ハーネス改善前)。改善の前後を比べるときに使う。
