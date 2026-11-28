---
name: start-phase
description: 新しいフェーズを開始する。取り込む要件を選び、docs/prompts/phaseXX.md(契約)を作成して承認を待つ。「次のフェーズを始めて」「phaseXX を開始」と頼まれたときに使う。
---

# start-phase

フェーズの契約(prompt)を作り、**承認を得るまで実装しない**ためのスキル。

## 手順

1. 現状を読む
   - `docs/status.md`(現在地、未反映リスト、取り込み待ち REQ)
   - `docs/roadmap.md`(次のフェーズの目的と対象 REQ)
   - 直前フェーズの `docs/results/phaseXX.md`(申し送り)
2. 要件を取り込む
   - `docs/requirements/` の `proposed` を一覧にし、それぞれ「今回取り込む / 後で / 却下を提案」を人に提案する
   - 取り込むものは `accepted` → `planned`(`phase:` を記入)にする(人の同意後)
3. prompt を作る
   - `docs/prompts/_template.md` を元に `docs/prompts/phaseXX.md` を作成
   - 必ず「Step 0: 調査・計画」と「承認後の作業」を分ける
   - 「設計書更新範囲」を書く(なしでもよいが明記する)
   - 前フェーズまでに分かっている事実は「前提・既知の事実」に書き、再調査させない
4. 運用文書を更新する
   - `docs/roadmap.md`: 該当フェーズを `in-progress`、対象 REQ を記入
   - `docs/status.md`: 現在フェーズ・段階(prompt 作成済み / Step 0 未着手)・次にやること
5. 人に提示する
   - prompt の要点、取り込んだ REQ、決めてほしいことを示し、**承認を待つ**
   - 承認後、prompt を最初のコミットとしてコミットする(`docs: add phaseXX prompt`)

## してはいけないこと

- prompt のコミット前に実装を始める
- 人の同意なしに REQ の状態を `accepted` 以上にする
