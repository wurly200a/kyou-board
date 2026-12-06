# 手順: フェーズを始める(start-phase)

> きっかけ: 「次のフェーズを始めて」「phaseXX を開始」と頼まれたとき。
> 目的: フェーズの契約(prompt)を作り、**承認を得るまで実装しない**。
> 規約の正本は `docs/workflow.md`(§1 フェーズの一周)。この文書は手順だけを書く。

## 手順

1. 現状を読む
   - `docs/status.md` の末尾の節(現在地)と、`docs/roadmap.md` の「フェーズ未割当の課題」(このフェーズで扱えるもの)
   - `docs/roadmap.md`(次のフェーズの目的と対象 REQ)
   - 直前フェーズの `docs/results/phaseXX.md`(申し送り)
   - 子フェーズ(`phaseXXa` など)を始める場合は、親の prompt と親の results(Step 0 の結果)も読む
2. 要件を取り込む
   - `docs/requirements/` の `proposed` を一覧にし、それぞれ「今回取り込む / 後で / 却下を提案」を人に提案する
   - 取り込むものは `accepted` → `planned`(`phase:` を記入)にする(人の同意後。同意は、誰がどこで同意したかをユーザー名と根拠で prompt に書く)
3. prompt を作る
   - `docs/prompts/_template.md` を元に `docs/prompts/phaseXX.md` を作成
   - 「Step 0: 調査・計画」と、承認後の `Step 1` 以降を分けて書く(各 Step に完了確認を書く。
     マージ条件は分かる範囲で書き、Step 0 の作業計画で確定する。`docs/workflow.md` §8)
   - 「設計書更新範囲」を書く(なしでもよいが明記する)
   - 「成果物の更新」を書く: `docs/deliverables.md` を読み、このフェーズで更新が要る成果物を Step に入れる(なしでもよいが明記する。`docs/workflow.md` §2「deliverables.md」)
   - 前フェーズまでに分かっている事実は「前提・既知の事実」に書き、再調査させない
   - REQ-ID は `[REQ-xxx](../requirements/REQ-xxx.md)` のリンクで書く(`run.sh check` が検査する)
   - 子フェーズの prompt は、冒頭に親の prompt と親の results(Step 0 の結果)への参照を書く。
     親の Step 0 で決まったことは「前提・既知の事実」に書き、Step 0 は残りの確認だけにする
4. 運用文書を更新する
   - `docs/roadmap.md`: 該当フェーズを `in-progress`、対象 REQ をリンクで記入。Phase 列の番号の脇に
     `[prompt](prompts/phaseXX.md)` を付ける(`docs/workflow.md` §2「roadmap.md」)
   - `docs/roadmap.md` の「フェーズ未割当の課題」: このフェーズで扱うものを「➡ phaseXX へ移した」にし、prompt に書く
   - `docs/status.md`: 末尾に `## YYYY-MM-DD 時点(phaseXX 開始)` の節を足す(目的、対象 REQ、次にやること)
5. PR にして人に提示する
   - main から `pXX/prompt` を切ってコミットし(`docs: add phaseXX prompt`)、`docs/procedures/open-pr.md` で PR を出す
   - prompt の要点、取り込んだ REQ、決めてほしいことを示し、**承認を待つ**
   - 承認までは PR の中で本文を直してよい。**人が PR をマージした時点で prompt は確定**
   - Step 0 は、マージ後に main から `pXX/s0-<slug>` を切って始める

## Step 0 を終えたとき

1. 調査結果・選択肢と推奨・作業計画(Step 1 以降の一覧)を `docs/results/phaseXX.md` の「Step 0 の結果」に書く。
   roadmap の Phase 列に `[results](results/phaseXX.md)` を付ける
   - 作業計画には Step ごとに **マージ条件**(`docs/workflow.md` §8 の型)と、依存する Step を書く。
     型に当てはまらない Step、長い依存の連鎖(積むのが 2 段以上になる並び)は、分け方・順序を見直す
2. **分割の判断**: 次のどちらかに当たる場合は、分割案(`phaseXXa` / `phaseXXb` …の範囲と REQ の割り振り)を出す
   - 承認後の Step が 6 つを超える
   - 別々に使える(別々に閉じられる)成果物が複数ある
3. `pXX/s0-<slug>` で `docs/procedures/open-pr.md` に従って PR を出し、人に提示して止まる
4. 人の返答を待つ
   - 修正の指示があれば、Step 0 の PR の中で results を直して push する(まだマージ前なので直してよい)
   - **人が Step 0 の PR をマージした時点で承認**。エージェントは承認の記録を Step 0 の PR に足すためにマージを待たせない
5. マージされたら、承認の記録を**次の PR の最初のコミット**に入れる
   - prompt 末尾に `## Addendum YYYY-MM-DD: Step 0 の承認` を書く(人の返答の要約。分割する場合は分け方も)。
     返答した人とマージした人を、ユーザー名と根拠で書く(例: `(octocat の回答、#12 のコメント。octocat が #12 をマージ、2026-12-05)`。`docs/workflow.md` §2「人の書き方」)
   - `docs/status.md` の末尾に `## YYYY-MM-DD 時点(phaseXX Step 0 承認)` の節(決まったことと作業計画の要点、次にやること)を足す
   - 分割しない場合: 次の PR は Step 1(main から `pXX/s1-<slug>` を切る)。コミットは `docs: phaseXX addendum — step 0 approval`
   - 分割する場合: 次の PR は最初の子の prompt(`pXXa/prompt`)。roadmap に子の行 `01a` / `01b` …を追加し(親の行 `01` は prompt・results のリンクを持ったまま残す)、
     REQ の `phase:` を書き換え、最初の子の prompt をこの手順の 3 から作る。2 つ目以降の子は、前の子を閉じてから作る(見積もりが良くなるため)
   - 承認の返答が PR のコメントではなく会話などで来た場合も同じ(マージが承認。返答の要点を Addendum に書く)

## してはいけないこと

- prompt の承認前に実装を始める
- 人の同意なしに REQ の状態を `accepted` 以上にする
- prompt や Step 0 の PR をエージェントがマージする(マージが承認)
