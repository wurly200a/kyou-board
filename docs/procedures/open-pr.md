# 手順: PR を出す(open-pr)

> きっかけ: Step(または Step の一部)が完了確認を満たしたとき。prompt を作ったとき、Step 0 の結果を書いたとき、
> フェーズを閉じたとき(文書の PR)。フェーズ外作業(task)の prompt・作業・close。ハーネスを変えたとき(base は harness ブランチがあれば harness、なければ main)。
> 目的: main を壊さない小さな PR を出し、人がすぐマージできる状態にする。
> 規約の正本は `docs/workflow.md`(§7 Git、§8 main を壊さずに小さく入れる)。この文書は手順だけを書く。

## 手順

1. ブランチを確認する
   - main(積む場合は前の PR のブランチ、ハーネスで harness ブランチがあれば harness)から切った、§7 の名前のブランチにいる
   - 古ければ base に rebase する(`git fetch origin && git rebase origin/<base>`)
   - harness → main の取り込みはこの手順の対象外(§7「任意: harness ブランチを持つ運用」)
2. マージ条件を確認する
   - prompt の Step(または Step 0 の作業計画)に書いたマージ条件の型(§8)のとおりになっている
   - 未完成の部分は main から到達できない(未接続、または既定で無効)。無効の裏に置いた場合は、有効にしたビルドも通る
3. 大きさを確認する
   - `git diff --stat origin/main...HEAD`(積んでいる場合は前のブランチとの差)で、目安(差分 400 行程度。§7)に収まっている
   - 超えていたら分ける。先に出せるもの(準備のリファクタ、機械的変更、追加のみの部分)を別の PR にする
   - 1 つの PR に、無関係な変更(ついでの修正、フォーマット)を混ぜない
4. `scripts/run.sh ci` を実行し、`logs/ci.log` で成功を確認する(失敗なら PR にしない)
5. フェーズの記録は PR ごとには更新しない
   - results の「PR」の表は close-phase(フェーズ外作業は task の close)でまとめて書く(PR 番号を書き戻すコミットは作らない。`docs/workflow.md` §7「並行する PR の衝突を減らす」)
   - status.md も PR ごとには更新しない(節を足すのはフェーズの境界など。`docs/workflow.md` §2「status.md」)
   - roadmap に課題(U-番号)を足した場合、先にマージされた PR と番号が重なっていれば rebase のときに振り直す
6. push して PR を作る
   - `git push -u origin <ブランチ>`
   - タイトル: 英語。`<type>: <要約> (phaseXX step N)`。prompt・Step 0・close も `(phaseXX prompt)` `(phaseXX step 0)` `(phaseXX close)` を付ける
     (close-phase で results の「PR」の表を作る材料になる)。ハーネスは `harness: <要約>`。
     フェーズ外作業(task)は末尾に `(task-YYYYMMDD-<slug>)`、prompt と close は `(task-YYYYMMDD-<slug> prompt)` `(task-YYYYMMDD-<slug> close)` を付ける
     (ハーネスの変更なら `harness: <要約> (task-YYYYMMDD-<slug>)`)。squash でそのまま main(harness)のコミットメッセージになる
   - 説明: **英語の節のあとに、同じ内容の日本語の節**を置く(1 行ごとに英日を混ぜない)。書く内容は
     - 何を変えたか(1〜3 行)
     - マージ条件の型と、未完成の部分がどう到達不能になっているか
     - 確認したこと(`scripts/run.sh` のタスク、`captures/` のパス、確認手順)
     - prompt の Step と REQ へのリンク
     - 積んでいる場合: 「Depends on #<番号>」/「#<番号> に依存します」(強調して冒頭近くに)
     - 人に決めてほしいことがあれば、その一覧

     形(見出しは英語の節と日本語の節で対応させる。不要な小見出しは省く):

     ```markdown
     ## Summary
     <何を変えたか>

     **Depends on #<番号>**

     ### Merge condition
     ### Verification
     ### Decisions requested
     ### Links

     ## 概要(日本語)
     <同じ内容の日本語>

     **#<番号> に依存します。**

     ### マージ条件
     ### 確認したこと
     ### 決めてほしいこと
     ### リンク

     🤖 <エージェントの署名など>
     ```
   - `gh pr create --base <base> --title ... --body-file ...`。`gh` が使えない場合は、compare の URL
     (`https://github.com/<owner>/<repo>/compare/<base>...<ブランチ>`)とタイトル・説明を人に示す
7. 次の作業に進む
   - 次の Step がこの PR に依存しない → main から新しいブランチを切って続ける
   - 依存する → この PR のブランチの上に 1 段だけ積んで続けてよい(base はこのブランチ)
   - すでに 1 段積んでいる、または prompt・Step 0 の PR(承認ゲート)→ 止まって、人にマージを頼む
8. マージされたと分かったら
   - 積んでいたブランチがあれば付け替える(§7「積む(stack)は 1 段まで」の `git rebase --onto`)
   - ローカルのマージ済みブランチを消す

## してはいけないこと

- PR をマージする(マージは人)
- main や harness に直接 push する
- 2 段以上積む
- CI が通らない状態でレビューを頼む
- マージ条件に当てはまらない(main から到達できる未完成の)変更を PR にする
