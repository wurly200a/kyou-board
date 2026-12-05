# task-20261205-combine-close: ハーネス以外の task で、作業の PR に close を含めてよい場合を決める

- 作成日: 2026-12-05
- 種類: ハーネス
- 出所: 会話(2026-12-05)。task-20261205-harness-from-main を閉じた後の、作業の PR と close の PR を分ける理由の確認
- 関係する REQ: なし

## 目的

フェーズ外作業(task)で、作業の PR と close の PR を 1 本にまとめてよい条件を作法に書く。
ハーネス以外の小さな task で、PR の本数を減らす。

## 前提・既知の事実

- 今の `docs/procedures/task.md` は、作業の PR と close の PR(`t/<slug>/close`)を別にする形だけを書いている。まとめてよい場合には触れていない。
- 分ける理由(会話で確認、2026-12-05):
  1. ハーネスの task: harness ブランチに移す `harness:` のコミットに results・roadmap・status が混ざると、移すときにプロジェクトの記録が漏れる
     (results は harness にないファイルなので、衝突せずに追加される)。ただし harness への公開はこのプロジェクト固有の事情で、汎用の作法には書かない
     (task-20261205-harness-from-main の Addendum)。汎用の理由としては「ハーネスの変更とプロジェクトの記録を 1 つの PR に混ぜない」(workflow.md §7)。
  2. results は main に入った後の状態の記録なので、マージ前に書くと、作業の PR の番号やマージ後の確認を書けない。
  3. 作業の PR が複数あると、どれに close を含めるかが曖昧になる。
  4. タイトルの種類(`harness:` と `docs: close`)が混ざる。
- ハーネス以外の task では 1 が当てはまらず、作業が 1 PR でマージ後に確かめることがなければ 2〜4 の問題は小さい。
  調査の task は調べた結果そのものが results なので、まとめるのが自然。

## やること

1. 作法の書き足し(ブランチ: main から `harness-change/combine-close`)
   - `docs/procedures/task.md`「閉じる」に、作業の PR に close を含めてよい条件を書く。条件は次のすべてを満たすこと:
     - 種類がハーネスではない
     - 作業が 1 つの PR で済む
     - マージ後に確かめることがない(人による設定の変更、main での確認など)
   - 含める場合の書き方: 作業のブランチ(`t/<slug>/<作業の slug>`)に results・roadmap・status の更新を含める。
     results の「PR」の表には、その PR を「作業と close」として書く(番号は PR を作った後に書き足す)。
     タイトルの末尾は `(task-YYYYMMDD-<slug> close)`。
   - `docs/workflow.md` §1「フェーズ外作業」に 1 行で触れ、task.md を指す。
   - 完了確認: `scripts/run.sh ci` が通る。

## 完了条件

- 書き足しが main に入っている。
- `scripts/run.sh ci` が通る。

## 範囲外

- harness ブランチへの公開(公開は「未」のまま閉じ、必要なときに `docs/harness-publishing.md` で行う)。
- prompt と close を 1 本にまとめること(契約の承認が作業より先、という順序が崩れるため)。
- フェーズの close の扱い。

<!-- 承認(確定)後は本文を書き換えない。範囲の変更は Addendum として末尾に追記する -->
