# AGENTS.md

このリポジトリは、フェーズ単位の契約(prompt)と記録(results)で開発を進めます。
詳細な手順・規約の正本は `docs/workflow.md` です。ここには原則と入口だけを書きます。

## セッション開始時に必ず読む

1. `docs/status.md` の末尾の節 — 今どのフェーズの、どの段階にいるか(オープン中の PR は `gh pr list`)
2. 進行中フェーズの `docs/prompts/phaseXX.md`(フェーズ外作業なら `docs/prompts/task-YYYYMMDD-<slug>.md`)— 今回の契約
3. 必要に応じて `docs/workflow.md`, `docs/roadmap.md`

status.md と prompt だけで次の作業が分からない場合は、推測で進めずに人に確認する。

## 原則

- **契約が先、作業が後。** フェーズの作業は `docs/prompts/phaseXX.md` が人に承認され、コミットされてから始める。
  範囲が変わったら、prompt 末尾に日付付きの「追記(Addendum)」を書いてから進める。
  フェーズに属さない作業(ハーネスの改善、リポジトリの設定、単発の作業)も、契約が要るものは
  フェーズ外作業として `docs/prompts/task-YYYYMMDD-<slug>.md` を作る(prompt・results は main にだけ置く。workflow.md §1)。
- **承認ゲート。** 各フェーズは「Step 0: 調査・計画 → 人の承認 → Step 1〜N: 実装」の順。承認前に実装しない。
  外部に影響する判断(依存追加、データ形式、ピン割り当て、外部サービス利用)は特に承認を取る。
- **履歴は書き換えない。** `docs/prompts/` と `docs/results/` は、確定後に内容を変えない(訂正は追記)。
  prompt は人が承認した時点で確定する。
- **推定は推定と書く。** 写真・ログ・資料から読み取れないことは「不明」と明記し、人に確認する。
- **足す前に測る。** 「足りないはず」「必要なはず」という推定で、手順・設定・回避策(容量の確保、待ち時間、リトライ、権限の追加など)を足さない。
  先に測るか確かめ、その結果を根拠として results や PR 説明に書く。測れないときは推定と明記して人に確認する。
- **ずれは隠さず見える化。** 要件・設計・実装が一致していなくてよい。不一致は `docs/roadmap.md` の「フェーズ未割当の課題」に積む。
- **main へは小さな PR で。** 1 Step = 1 PR が基本。main は常に CI が通る状態に保ち、未完成の部分は
  main から到達できない形(未接続・既定で無効など)で入れる。エージェントは PR を作るが、**マージしない**(マージは人。workflow.md §7、§8)。

## コマンド実行

- ビルド・テスト・シミュレータ・モニタなど、時間がかかる/常駐するコマンドは
  **必ず `scripts/run.sh <task>` 経由**で実行し、結果は `logs/<task>.log` を読む。
- 新しい作業が必要になったら `scripts/tasks/<task>.sh` を追加する(規約は workflow.md)。
- `run.sh` を経由しない直接実行は、短い確認コマンド(`ls`, `git status` 等)に限る。
- 確認の証拠(シリアルログ、画面、写真、計測)は `captures/<名前>/` に置く(git 管理外。workflow.md §5)。
- ハーネス(作法・手順書・テンプレート・run.sh・check・CI)の変更は `harness-change/<slug>` で行い、フェーズの作業ブランチでは直さない。
  `harness` ブランチがあればそこから切って harness への PR に、なければ main から切って main への PR にする(workflow.md §7)。

## 要件と文書

- 新しい要求・気づきは `docs/procedures/intake-requirement.md` に従って `docs/requirements/REQ-xxx.md` に `proposed` として登録する。
- アーキテクチャ設計書(`docs/architecture/`)は「現在の正」。各ファイル先頭の `reqs:` と `state:` を保つ。
- 設計判断は `docs/adr/` に ADR として残し、関係する REQ ID を書く。
- roadmap・prompt・results の REQ-ID は要件ファイルへのリンクで書く(`run.sh check` が検査する)。

## 手順書(`docs/procedures/`)

次のように頼まれたら、対応する手順書を読んでから従う。手順書はエージェントの種類に依存しない普通の文書。

| 頼まれたこと | 読む手順書 |
|---|---|
| 「キックオフして」「このリポジトリにハーネスを入れて始めたい」(phase01 より前に 1 回) | `docs/procedures/kickoff.md` |
| 「次のフェーズを始めて」「phaseXX を開始」、Step 0 を終えたとき | `docs/procedures/start-phase.md` |
| 「フェーズを閉じて」「phaseXX 完了」 | `docs/procedures/close-phase.md` |
| Step を終えたとき、prompt・Step 0・close の文書やハーネスの変更をコミットしたとき、「PR にして」 | `docs/procedures/open-pr.md` |
| 「単発でこれをやりたい」「ハーネスを改善したい」など、フェーズに属さない作業を始める・閉じるとき | `docs/procedures/task.md` |
| 「こういう機能がほしい」「要件を追加」、作業中に新しい要求に気づいたとき | `docs/procedures/intake-requirement.md` |

## 読まないもの

- `facilitator/` は進行役(人)専用。エージェントは読まない・参照しない。
- `logs/` は実行ログ。必要な task のログだけを読む。`captures/` も必要なものだけを読む。

## 言語

- 文書は日本語。コード中の識別子・コミットメッセージは英語。
