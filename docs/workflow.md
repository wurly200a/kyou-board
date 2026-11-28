# 開発の作法(workflow)

この文書が作法の正本です。`AGENTS.md` は入口と原則だけを持ち、細部はここを参照します。

---

## 1. フェーズの一周

```
[要求の受付] ──(いつでも)──▶ docs/requirements/REQ-xxx.md (proposed)
                                      │
start-phase ─▶ 取り込む REQ を選ぶ ─▶ prompts/phaseXX.md を作成・コミット
                                      │
                         ┌────────────┴────────────┐
                         ▼                          │
                  調査・計画(Step 0)               │ 範囲変更は
                         │                          │ prompt 末尾に
                  ── 人の承認ゲート ──              │ Addendum
                         │                          │
                  実装・検証(run.sh 経由)  ◀───────┘
                         │
close-phase ─▶ results/phaseXX.md, REQ 状態更新, status.md, roadmap.md
```

### マイルストーン・トラック・フェーズ
- **マイルストーン**(M1, M2, …): 順番に進む大きなまとまり。ゴールと完了条件を roadmap に書く。
  区切りで Release を切り、アーキテクチャ設計書の PDF をその版として添付する。
- **トラック**: 1 つのマイルストーンの中で並行する系統(例: software / hardware / enclosure)。
  並行作業がないマイルストーンでは使わない。
- **フェーズ**: 作業の単位。番号は**マイルストーンをまたいで通し**(`phase01`, `phase02`, …)。
  途中で分割したら `phase03a`, `phase03b`。番号は roadmap.md で予約し、prompt と results で同じ番号を使う。

### 承認ゲート
- prompt には必ず「Step 0: 調査・計画」と「承認後の作業」を分けて書く。
- Step 0 の出力(調査結果、選択肢と推奨、作業計画)を人に提示して止まる。
- 人の返答(承認・修正指示)は prompt の Addendum に要約して残す。

### Addendum(追記)
prompt 末尾に追記する。既存部分は書き換えない。

```markdown
## Addendum 2026-12-05
- 変更: ボタン長押しを対象外にする(REQ-007 を次フェーズへ)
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
  `direct` バックエンドではバックグラウンドで起動し、PID を `logs/<task>.pid` に書く。
  停止は `scripts/run.sh stop <task>`。
- 人が手で実行する場合も run.sh を経由する(エージェントがログを読めるように)。
- CI(`.github/workflows/ci.yml`)は `scripts/run.sh ci` を呼ぶだけにする。
  **手元で `run.sh ci` が通れば CI も通る**状態を保つ。

### バックエンド(実行先)
環境変数 `RUN_BACKEND` で切り替える。リポジトリの作法は同じで、実行先だけが変わる。

| 値 | 動き | 想定 |
|---|---|---|
| `direct`(既定) | その場で実行し、ログをファイルにも出す | CI、VS Code tasks、そのまま |
| `herdr` | `scripts/backends/herdr.sh` に委譲(ペインで実行) | ターミナル派の個人環境 |

`RUN_BACKEND` は各自のシェル設定か `.env.local`(git 管理外)で設定する。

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
| スキル | `.github/skills/` | `.github/skills/` | `.github/skills/` を参照するよう依頼 |
| 実行 | run.sh(herdr 可) | run.sh(tasks.json から) | run.sh(herdr 可) |

個人の追加指示(例: herdr のペイン運用)はリポジトリに入れず、
`contrib/personal-instructions/` の例を参考に各自の場所に置く。

---

## 7. Git

- 1フェーズ = 1ブランチ(`phase/XX-<slug>`)を推奨。prompt のコミットを最初に置く。
- コミットメッセージは英語。PR 説明は英語+日本語。
- 秘密情報(Wi-Fi パスワード、API トークン)はコミットしない。`.env.local` か CI の secrets を使う。
