# 手順: フェーズ外作業(task)を始める・閉じる

> きっかけ: 「単発でこれをやりたい」「ハーネスを改善したい」「U-xx をやって」など、roadmap のフェーズに属さない作業を頼まれたとき。
> 目的: フェーズと同じく契約(prompt)を先に作って承認を得て、終わったら記録(results)を残す。フェーズより軽く回す。
> 規約の正本は `docs/workflow.md`(§1「フェーズ外作業(task)」)。この文書は手順だけを書く。

## 始める

1. 契約が要るかを決める
   - `docs/workflow.md` §1「フェーズ外作業」の「契約を作る作業」に当たるか。当たらない小さな修正は、task にせず PR だけにする
   - 製品の機能なら task にしない(`docs/procedures/intake-requirement.md` で REQ にする)
   - 迷ったら人に確認する
2. 現状を読む
   - `docs/status.md` の末尾の節、`docs/roadmap.md` の「フェーズ外作業」と「フェーズ未割当の課題」(元になる U-番号があるか)
3. ID を決める
   - `task-YYYYMMDD-<slug>`(日付は今日、slug は英小文字・数字・`-`)。ハーネスの変更なら、slug は `harness-change/<slug>` と揃える
4. prompt を作る
   - `docs/prompts/_template-task.md` を元に `docs/prompts/task-YYYYMMDD-<slug>.md` を作成
   - 調べてから決めることがある場合だけ Step 0 を書く(なければ Step 0 の節を消す)
   - 出所や前提に、誰の依頼・回答かをユーザー名と根拠で書く(`docs/workflow.md` §2「人の書き方」)
   - REQ-ID は `[REQ-xxx](../requirements/REQ-xxx.md)` のリンクで書く(`run.sh check` が検査する)
5. 運用文書を更新する
   - `docs/roadmap.md` の「フェーズ外作業」の表に行を足す(表がなければ、フェーズの後・「フェーズ未割当の課題」の前に作る。形は `docs/workflow.md` §2「roadmap.md」)。
     種類を書き(ハーネスの改善なら `ハーネス`)、状態は `in-progress`、ID の脇に `[prompt](prompts/task-YYYYMMDD-<slug>.md)` を付ける。元の U-番号があれば出所に書く
   - `docs/status.md`: 末尾に `## YYYY-MM-DD 時点(task-YYYYMMDD-<slug> 開始)` の節を足す(目的、次にやること)
6. PR にして人に提示する
   - main から `t/<slug>/prompt` を切ってコミットし(`docs: add task-YYYYMMDD-<slug> prompt`)、`docs/procedures/open-pr.md` で PR を出す。
     タイトルの末尾に `(task-YYYYMMDD-<slug> prompt)` を付ける
   - **人が PR をマージした時点で prompt は確定**(承認)。それまで作業を始めない

## 作業する

- ハーネスの変更: main から `harness-change/<slug>` を切る(`docs/workflow.md` §7)。prompt・results・roadmap・status の更新は混ぜない
  (ハーネスの変更だけの PR にする)
- それ以外: main から `t/<slug>/<作業の slug>` を切る
- PR のタイトルの末尾に `(task-YYYYMMDD-<slug>)` を付ける(閉じるときに PR の一覧を作る材料)。PR を出す手順は `docs/procedures/open-pr.md`
- Step 0 を書いた場合は、`docs/procedures/start-phase.md`「Step 0 を終えたとき」と同じく、results の「Step 0 の結果」を PR にして承認を待つ
- 範囲が変わったら、prompt 末尾に Addendum を書いてから進める(誰の指示・回答かを、ユーザー名と根拠で書く)
- 作業が 1 PR で済む小さな task は、作業の PR に close を含めてよい場合がある(下の「作業の PR に close を含める場合」)

## 閉じる

1. 完了条件を確認する
   - prompt の完了条件と Addendum を読む
   - 作業の PR がすべて main に入っている(未マージがあれば閉じずに報告する)
   - main から `t/<slug>/close` を切り、`scripts/run.sh ci` を実行し、`logs/ci.log` で成功を確認する
2. results を書く
   - `docs/results/_template-task.md` を元に `docs/results/task-YYYYMMDD-<slug>.md` を作成(Step 0 の結果を書いたファイルがあれば、それに追記する)
   - 「PR」の表の材料は `gh pr list --state merged --search "task-YYYYMMDD-<slug> in:title" --json number,title,mergedAt`
   - 判断と理由で、人が決めたものはユーザー名と根拠を書く(`docs/workflow.md` §2「人の書き方」)。PR をマージした人は `gh pr view <番号> --json mergedBy` で分かる
3. 運用文書を更新する
   - `docs/roadmap.md`: 「フェーズ外作業」の行を `done` にし、`[results](results/task-YYYYMMDD-<slug>.md)` を付ける。
     元の U-番号があればクローズする(取り消し線と経緯。経緯に task の ID を書く)。新しい課題があれば U-番号で積む
   - `docs/status.md`: 末尾に `## YYYY-MM-DD 時点(task-YYYYMMDD-<slug> 完了)` の節を足す(何ができたか、持ち越し、次にやること)
4. コミットし(`docs: close task-YYYYMMDD-<slug>`)、`docs/procedures/open-pr.md` で PR を出す。
   タイトルの末尾に `(task-YYYYMMDD-<slug> close)` を付ける。results の確定は PR のマージ時点

### 作業の PR に close を含める場合

次の**すべて**を満たす task は、close の PR を別に作らず、作業の PR に close を含めてよい。
- 種類が `ハーネス` ではない(ハーネスの変更とプロジェクトの記録を 1 つの PR に混ぜない。`docs/workflow.md` §7「ブランチの役割」)
- 作業が 1 つの PR で済む
- マージ後に確かめることがない(人による設定の変更、main での確認など)

例: 調べた結果そのものが results になる調査、1 PR で済む保守。満たさないときや迷うときは、上の手順どおり close の PR を分ける。

含めるときは、上の手順 1〜3 を作業のブランチ(`t/<slug>/<作業の slug>`)の上で行う。
- 手順 1 の「作業の PR がすべて main に入っている」は、「この PR だけで作業が終わる」と読み替える。`scripts/run.sh ci` はこのブランチで通す
- results の「PR」の表には、この PR を「作業と close」として書く。番号は PR を作った後に書き足して push する
- PR のタイトルの末尾は `(task-YYYYMMDD-<slug> close)`。results の確定は PR のマージ時点

## してはいけないこと

- prompt の承認前に作業を始める
- 確定した prompt の本文を書き換える(訂正は Addendum)
- PR をエージェントがマージする
