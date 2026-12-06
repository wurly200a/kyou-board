# kyou-board(今日ボード)

家族が毎日の小さな用事を忘れないための、卓上(玄関)に置く小さなデバイス。
最初の機能はゴミ出し日のリマインダー:前の晩と当日の朝に知らせ、ボタンで「済み」にする。

- MCU: ESP32(ESP32-DevKitC-VE / WROVER-E)、表示: 0.96" 128×64 OLED、入力: タクトスイッチ、出力: LED
- 言語: C++(ESP-IDF 5.5)、UI: LVGL
- 実行ターゲット: **ホスト(Linux + SDL)/ QEMU / 実機** の 3 つ。ハードウェアがなくても開発・テストできる
- ビルド: Docker のビルダーコンテナ(手元と CI で同じイメージ)

## 開発の進め方

AI エージェント(GitHub Copilot CLI / VS Code / Claude Code など)と一緒に、
**フェーズ単位の契約(prompt)と記録(results)**で進めます。入口は `AGENTS.md`、作法の正本は `docs/workflow.md`。

```
マイルストーン(順番のまとまり)
  └ トラック(並行する系統。必要なときだけ)
      └ フェーズ(作業の単位。番号は通し)
```

| マイルストーン | ゴール |
|---|---|
| M1 | ブレッドボード上の試作機が 3 ターゲットで動き、設計書が PDF で出る |
| M2 | 単体の製品にする(JLCPCB 基板・電池・筐体)、クラウド対応 |

詳細は `docs/roadmap.md`、現在地は `docs/status.md`。

## 文書の 4 分類

| 種類 | 場所 | 性質 |
|---|---|---|
| 要求(何を・なぜ) | `docs/brief.md`, `docs/requirements/` | いつでも届く・変わる |
| 設計(今どうなっているか) | `docs/architecture/`(アーキテクチャ設計書), `docs/adr/`, `docs/hw/` | 常に「現在の正」。PDF の元 |
| 経過記録(何をしたか) | `docs/prompts/`, `docs/results/` | 書いたら変えない履歴(フェーズと、フェーズ外作業 `task-*`) |
| 運用状態(計画と現在地) | `docs/roadmap.md`, `docs/status.md`, `docs/deliverables.md` | 計画と、今どこにいるか。何をいつ成果物として出すか |

要求・設計・実装はずれていて当たり前。**禁止せず、見えるようにする**。

## 実行の窓口

```sh
scripts/run.sh list          # 定義済みタスク一覧
scripts/run.sh check         # 文書・要件の整合チェック
scripts/run.sh ci            # CI と同じものを手元で
scripts/run.sh builder-info  # ビルダーコンテナの確認
```

- ログは必ず `logs/<task>.log` に出る。エージェントはこれを読む。
- 確認の証拠(シリアルログ、画面、写真、計測)は `captures/<名前>/` に残す(タスクには `CAPTURE_DIR` が渡る)。
- 実行先は `RUN_BACKEND` で切替(既定 `auto`: herdr の中なら herdr のペイン、それ以外は `direct`。`scripts/backends/hpane.sh`)。VS Code からは `.vscode/tasks.json` 経由で同じ `run.sh` を呼ぶ。

## ディレクトリ

```
AGENTS.md                 エージェントの入口(CLAUDE.md はこれを参照)
docs/
  workflow.md             作法の正本
  procedures/             手順書(kickoff / start-phase / close-phase / task / open-pr / intake-requirement)
  brief.md                最初の要求
  roadmap.md / status.md  計画と現在地
  deliverables.md         成果物定義(何を・どこに・いつ提供するか)
  prompts/ results/       契約と記録(phaseXX: フェーズ、task-YYYYMMDD-<slug>: フェーズ外作業)
  requirements/           REQ-xxx.md(1 要件 1 ファイル)
  adr/                    設計判断
  architecture/           アーキテクチャ設計書(book.yaml の順に結合して PDF)
  hw/                     配線(ブレッドボード配置)、写真、KiCad
.github/workflows/ci.yml  ステップごとに run.sh <task>(並びは ci.sh と同じ)
scripts/run.sh            実行の唯一の窓口
scripts/lib/builder.sh    ビルダーコンテナ呼び出し(in_builder)
.harness/                 ハーネスのプロジェクトごとの設定(必須ファイルなど)
facilitator/              進行役(人)専用。エージェントは読まない
contrib/                  個人の実行環境の設定例(herdr 用指示など)、ハーネスの導入の指示書の雛形
logs/                     各タスクの最新の実行ログ(git 管理外)
captures/                 確認の証拠(git 管理外。残すものは docs/ にコミット)
```
