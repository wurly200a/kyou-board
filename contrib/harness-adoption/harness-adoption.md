# ハーネス導入の指示書(エージェント向け)

<!--
この文書は、このハーネスを「既存の資料があるリポジトリ」に入れるときの指示書の雛形。
このリポジトリでは使わない(エージェントは読まなくてよい)。導入先のリポジトリの直下に
harness-adoption.md としてコピーし、「1. このリポジトリの前提」を埋めてからエージェントに渡す。
0. の参照元のコミットは、導入するときの harness の先頭に合わせて書き換えてよい。
-->

> この文書は、参照リポジトリのハーネス(フェーズ単位の契約と記録で進める開発の作法)を、**このリポジトリに移植する**ための指示です。
> 移植が終わったら、この文書は `docs/harness/adoption.md` に移し、以後は `AGENTS.md` を入口にします。

## 0. 参照元(読み取り専用。参照元のリポジトリには何も書かない)

```sh
git clone https://github.com/wurly200a/kyou-board ../harness-ref
git -C ../harness-ref fetch origin harness main
git -C ../harness-ref worktree add ../harness-ref-harness 94b541a   # ハーネス本体(harness ブランチ)
git -C ../harness-ref worktree add ../harness-ref-main    a0f1d6c   # 補助: trace.sh と、実運用の例(phase01〜03 の prompt / results)
```

- **参照するのは harness(`../harness-ref-harness`)。** 作法・手順書・テンプレート・スクリプト・CI はすべてここから持ってくる。
  main(`../harness-ref-main`)からは、harness にまだない `scripts/lib/trace.sh` だけを持ってくる。phase01〜03 の prompt・results は、書き方の例として読むだけにする。
  main の workflow.md なども同じ内容だが、題材(ESP32 のタスク、CI のジョブ)が混ざっているので使わない。
- 作法の正本は `../harness-ref-harness/docs/workflow.md`。手順は `docs/procedures/`。
- **移植そのものは `../harness-ref-harness/docs/procedures/kickoff.md` に従う**(既存の資料・CI の取り込みを含む)。この文書は、このリポジトリ固有の補足だけを書く。
- 参照元はファームウェア(ESP32)のプロジェクト。**作法だけを持ってきて、題材(ゴミ出し、ESP32、OLED、KiCad など)は持ってこない。**
- 参照元のプロジェクト名や固有の内容を、このリポジトリの文書に書かない(出典は「参照元のハーネス 94b541a」とだけ書く)。

## 1. このリポジトリの前提(人が埋める。分からない欄は「不明」のまま始めてよい)

- 既存の要件らしき文書: `<パス>`(形式: <Markdown / Excel / ...>)
- 既存のアーキテクチャ設計書の雛形: `<パス>`
- 既存の文書生成 CI: `<ワークフローのパス>`(生成物: <PDF など>、使うコンテナ: <イメージ>)
- ソースコード: まだない。**関連するリポジトリを統合してシステムを作る**構成(統合の方式: <submodule / manifest / パッケージ参照 / 不明>)
- 使うエージェント: GitHub Copilot(CLI / VS Code)
- PR の説明の言語: <英日併記 / 日本語のみ>

## 2. 持ってくるもの・持ってこないもの

| 参照元 | 扱い |
|---|---|
| `AGENTS.md`, `CLAUDE.md` | 持ってくる。Copilot 用に `.github/copilot-instructions.md` を作り、`AGENTS.md` を読むように 1 行だけ書く |
| `docs/workflow.md` | 持ってくる。§4「ハードウェア文書」は削る。§5 の例・§8 の表の例をこのプロジェクトの題材に置き換える |
| `docs/procedures/*.md` | 持ってくる(`kickoff.md` を含む) |
| `docs/prompts/_template.md`, `docs/results/_template.md`, `docs/requirements/_template.md`, `docs/adr/_template.md` | 持ってくる |
| `scripts/run.sh`, `scripts/backends/`, `scripts/tasks/check.sh`, `scripts/tasks/ci.sh`, `scripts/tasks/repo-settings.sh`, `scripts/lib/ci_areas.sh`, `scripts/lib/builder.sh`, `.harness/` | 持ってくる。`.harness/required-files` はこのリポジトリの必須ファイルに書き換える。`builder.sh` の既定イメージは空にして、このプロジェクトで決める(ADR) |
| `scripts/tasks/builder-info.sh` | 中身(idf.py / qemu)を消し、イメージの確認だけにする |
| `.github/workflows/ci.yml`, `.github/ci-areas` | 持ってくる。領域は 4. で決める |
| `.gitignore`, `.vscode/tasks.json`, `contrib/` | 持ってくる。`.gitignore` の `sdkconfig.old`, `managed_components/` は消す |
| `../harness-ref-main/scripts/lib/trace.sh` | 持ってくる(要求一覧・トレーサビリティの生成)。`TRACE_TEST_DIRS` はこのプロジェクトに合わせる |
| `../harness-ref-main/scripts/tasks/doc.sh`, `.github/workflows/release.yml` | **持ってこない**。既存の文書生成 CI を `scripts/tasks/doc.sh` から呼ぶ形に包む(4.) |
| `docs/brief.md`, `docs/requirements/REQ-*.md`, `docs/adr/0*.md`, `docs/architecture/*`, `docs/hw/`, `docs/roadmap.md` と `docs/status.md` の中身 | **持ってこない**(参照元の題材)。形だけを真似る |
| `facilitator/` | 持ってこない |

## 3. 移植するときの注意(参照元に入っている改善)

参照元 94b541a には次がすでに入っている。持ってきたものを書き換えずに使う。
- 並行 PR の衝突を減らす作法(workflow.md §7「並行する PR の衝突を減らす」。results の PR の表は close でまとめて書く、1 項目 1 行、U-番号の振り直し)
- Step 0 の承認の Addendum は、Step 0 の PR のマージ後に次の PR に入れる(start-phase.md)
- プロジェクト固有の必須ファイルは `.harness/required-files`(`check.sh` は書き換えない)。このリポジトリでは `docs/hw/wiring.md` を入れない
- `scripts/run.sh repo-settings` で GitHub の設定を確かめる(人に実行してもらう)
- harness ブランチは作らない(main と短命のブランチだけ)

## 4. このリポジトリに合わせて決めること(Step 0 で人に提案する)

- **CI の領域**: ソースがないので、最初は `all .github/ scripts/` と `doc docs/` だけ。統合するリポジトリを入れたら領域を足す。
- **既存の文書生成 CI の取り込み**: 既存のワークフローの中身を `scripts/tasks/doc.sh` に移し、ci.yml の `doc` ジョブから `scripts/run.sh doc` で呼ぶ。
  既存のワークフローは、置き換えが確かめられたら消す(差し替えの型。workflow.md §8)。
- **既存の要件の取り込み**: 既存の文書を消さずに、1 要件 1 ファイルの `docs/requirements/REQ-xxx.md` を `proposed` で作り、`source:` に元の文書と節を書く。
  変換で判断が要ったものは「未確定事項」に書く。どこまで変換するかは人に確認する。
- **既存の設計書の雛形**: `docs/architecture/` に分割して置き、各ファイル先頭に `reqs:` と `state: draft` を付ける。
- **統合するリポジトリの扱い**(submodule / manifest / 版の固定)は ADR にする。決まるまでは roadmap の「フェーズ未割当の課題」に置く。
- **ビルダーのイメージ**: 既存の文書生成のコンテナを最初のビルダーにするか。ADR にする。

## 5. 進め方(小さな PR に分ける。どれもエージェントが作り、人がマージする)

| # | ブランチ | 中身 | マージ条件の型 |
|---|---|---|---|
| 1 | `harness-change/import` | 2. の「持ってくる」もの(kickoff.md の手順 2)。`ci.sh` の steps は `check` だけ。`scripts/run.sh check` と `ci` が通る | 追加のみ |
| 2 | `harness-change/kickoff-docs` | `docs/brief.md`(既存の文書から要約、推定は推定と書く)、空の `roadmap.md`(M1 と「フェーズ未割当の課題」)、`status.md` の最初の節 | 文書のみ |
| 3 | `p01/prompt` | phase01 の prompt: 既存の要件・設計書・文書生成 CI の取り込み(4.)。Step 0 は取り込み方の調査と提案 | 文書のみ |

- PR 1 は差分が 400 行を超えてよい(移植は機械的変更の扱い。PR の説明に参照元のコミット `94b541a` と、変えた箇所の一覧を書く)。
- PR 3 以降は `AGENTS.md` と `docs/procedures/` に従う。この文書の指示より、移植後の `docs/workflow.md` を正とする。
- 迷ったら推測で進めずに人に確認する。
