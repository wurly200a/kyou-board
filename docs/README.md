# 文書の地図

このリポジトリの文書の置き場所と役割です(ハーネスの文書。どのプロジェクトでも同じ形)。
製品の説明は最上位の [`README.md`](../README.md)、作法の細部は [`workflow.md`](workflow.md) にあります。

## サマリー

- 文書は 4 種類: **要求**(何を・なぜ)、**設計**(今どうなっているか)、**経過記録**(何をしたか)、**運用状態**(計画と現在地)。
- 設計は常に「現在の正」で、設計書 PDF の元になる。経過記録は書いたら変えない履歴。
- 要求・設計・実装はずれていて当たり前。**禁止せず、見えるようにする**(ずれは [`roadmap.md`](roadmap.md) の「フェーズ未割当の課題」に積む)。
- 今どこにいるかは [`status.md`](status.md) の末尾の節、次に何をするかの計画は [`roadmap.md`](roadmap.md)。

## 文書の 4 分類

| 種類 | 文書 | 役割 |
|---|---|---|
| 要求(何を・なぜ) | [`brief.md`](brief.md) | 最初の要求。要求の追加・変更で更新する |
| | [`requirements/`](requirements/) | 要件。1 要件 1 ファイル(`REQ-xxx.md`)。状態(proposed〜verified)を持つ |
| 設計(今どうなっているか) | [`architecture/`](architecture/) | アーキテクチャ設計書。`book.yaml` の順に結合して PDF にする |
| | [`adr/`](adr/) | 設計判断の記録(何を選び、なぜか) |
| | `hw/` | ハードウェアの文書(回路図、配線、写真)。ハードウェアを扱うプロジェクトのとき |
| 経過記録(何をしたか) | [`prompts/`](prompts/) | 契約。フェーズ(`phaseXX`)とフェーズ外作業(`task-YYYYMMDD-<slug>`)ごとに、何をするか |
| | [`results/`](results/) | 記録。何をしたか、判断と理由、根拠 |
| 運用状態(計画と現在地) | [`roadmap.md`](roadmap.md) | マイルストーンとフェーズの計画、フェーズ外作業、フェーズ未割当の課題 |
| | [`status.md`](status.md) | 現在地。節を末尾に足していく(最新は末尾) |
| | [`deliverables.md`](deliverables.md) | 成果物定義。何を成果物として、どこに・いつ提供するか |

いつ更新するか、書き換えてよいかは [`workflow.md`](workflow.md) §2。
この表にない `docs/` の中の文書(プロジェクト固有のもの)は、最上位の [`README.md`](../README.md) に書く。

## 作法と手順

| 文書 | 役割 |
|---|---|
| [`../AGENTS.md`](../AGENTS.md) | エージェントの入口と原則(`CLAUDE.md` はこれを参照) |
| [`workflow.md`](workflow.md) | 作法の正本 |
| [`procedures/`](procedures/) | 手順書(kickoff / start-phase / close-phase / task / open-pr / intake-requirement) |

## ディレクトリ(ハーネスのもの)

プロジェクト固有のもの(ソース、`docs/hw/` など)は最上位の [`README.md`](../README.md) に書く。

| 場所 | 中身 |
|---|---|
| [`docs/`](./) | 文書(この地図) |
| [`scripts/run.sh`](../scripts/run.sh) | 実行の唯一の窓口(`scripts/run.sh list` でタスクの一覧。[`workflow.md`](workflow.md) §5) |
| [`scripts/tasks/`](../scripts/tasks/) | タスク(`run.sh <task>` で呼ばれる) |
| [`scripts/lib/`](../scripts/lib/) | タスクの共通の関数(ビルダーコンテナの呼び出し `builder.sh` など) |
| [`scripts/backends/`](../scripts/backends/) | 実行先(バックエンド) |
| [`.github/workflows/ci.yml`](../.github/workflows/ci.yml)、[`.github/ci-areas`](../.github/ci-areas) | CI(ステップごとに `run.sh <task>`。並びは `ci.sh` と同じ)と、その領域 |
| [`.harness/`](../.harness/) | ハーネスのプロジェクトごとの設定(必須ファイルなど) |
| [`.vscode/tasks.json`](../.vscode/tasks.json) | VS Code から同じ `run.sh` を呼ぶ |
| [`facilitator/`](../facilitator/) | 進行役(人)専用。エージェントは読まない |
| [`contrib/`](../contrib/) | 個人の実行環境の設定例、ハーネスの導入・更新の指示書の雛形(`harness-adoption/`) |
| `logs/` | 各タスクの最新の実行ログ(git 管理外) |
| `captures/` | 確認の証拠(git 管理外。残すものは `docs/` にコミット) |
