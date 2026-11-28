# 手順: フェーズを始める(start-phase)

> きっかけ: 「次のフェーズを始めて」「phaseXX を開始」と頼まれたとき。
> 目的: フェーズの契約(prompt)を作り、**承認を得るまで実装しない**。
> 規約の正本は `docs/workflow.md`(§1 フェーズの一周)。この文書は手順だけを書く。

## 手順

1. 現状を読む
   - `docs/status.md`(現在地、未反映リスト、取り込み待ち REQ)
   - `docs/roadmap.md`(次のフェーズの目的と対象 REQ)
   - 直前フェーズの `docs/results/phaseXX.md`(申し送り)
   - 子フェーズ(`phaseXXa` など)を始める場合は、親の prompt と親の results(Step 0 の結果)も読む
2. 要件を取り込む
   - `docs/requirements/` の `proposed` を一覧にし、それぞれ「今回取り込む / 後で / 却下を提案」を人に提案する
   - 取り込むものは `accepted` → `planned`(`phase:` を記入)にする(人の同意後)
3. prompt を作る
   - `docs/prompts/_template.md` を元に `docs/prompts/phaseXX.md` を作成
   - 「Step 0: 調査・計画」と、承認後の `Step 1` 以降を分けて書く(各 Step に完了確認を書く)
   - 「設計書更新範囲」を書く(なしでもよいが明記する)
   - 前フェーズまでに分かっている事実は「前提・既知の事実」に書き、再調査させない
   - REQ-ID は `[REQ-xxx](../requirements/REQ-xxx.md)` のリンクで書く(`run.sh check` が検査する)
   - 子フェーズの prompt は、冒頭に親の prompt と親の results(Step 0 の結果)への参照を書く。
     親の Step 0 で決まったことは「前提・既知の事実」に書き、Step 0 は残りの確認だけにする
4. 運用文書を更新する
   - `docs/roadmap.md`: 該当フェーズを `in-progress`、対象 REQ をリンクで記入。Phase 列の番号の脇に
     `[prompt](prompts/phaseXX.md)` を付ける(`docs/workflow.md` §2「roadmap.md」)
   - `docs/status.md`: 現在フェーズ・段階(prompt 作成済み / Step 0 未着手)・次にやること
5. 人に提示する
   - prompt の要点、取り込んだ REQ、決めてほしいことを示し、**承認を待つ**
   - 承認されたら prompt は確定。最初のコミットとしてコミットする(`docs: add phaseXX prompt`)。
     承認前に途中経過をコミット・push してもよいが、その場合も承認までは本文を直してよい

## Step 0 を終えたとき

1. 調査結果・選択肢と推奨・作業計画(Step 1 以降の一覧)を `docs/results/phaseXX.md` の「Step 0 の結果」に書く。
   roadmap の Phase 列に `[results](results/phaseXX.md)` を付ける
2. **分割の判断**: 次のどちらかに当たる場合は、分割案(`phaseXXa` / `phaseXXb` …の範囲と REQ の割り振り)を出す
   - 承認後の Step が 6 つを超える
   - 別々に使える(別々に PR にできる)成果物が複数ある
3. 人に提示して止まる
4. 承認されたら、prompt 末尾に `## Addendum YYYY-MM-DD: Step 0 の承認` を書く(承認内容の要約。分割する場合は分け方も)
   - 分割する場合: roadmap に子の行 `01a` / `01b` …を追加し(親の行 `01` は prompt・results のリンクを持ったまま残す)、REQ の `phase:` を書き換え、
     最初の子の prompt をこの手順の 3 から作る。2 つ目以降の子は、前の子を閉じてから作る(見積もりが良くなるため)
   - 分割しない場合: そのまま Step 1 に進む

## してはいけないこと

- prompt の承認前に実装を始める
- 人の同意なしに REQ の状態を `accepted` 以上にする
