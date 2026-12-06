# ハーネスの公開(このプロジェクト固有)

このプロジェクトでは、ほかのプロジェクトがこのハーネスを導入できるよう、ハーネスだけの最新の状態を `harness` ブランチで公開する。
**この文書はこのプロジェクトにだけあり、harness ブランチには移さない**(ハーネスを使うほかのプロジェクトには、公開の手順は要らない)。
決めた経緯は `docs/prompts/task-20261205-harness-from-main.md`。

## 向き

```mermaid
flowchart LR
    HC["harness-change/slug<br/>ハーネスの変更(main から切る)"]
    M["main<br/>本線"]
    HP["harness-port/slug<br/>移す(harness から切る)"]
    H["harness<br/>ハーネスの公開"]
    HC -- "PR(squash)" --> M
    M -. "cherry-pick -x" .-> HP
    HP -- "PR(squash)" --> H
    H -. "取り込まない" .-x M
```

- ハーネスの変更は、ほかの作業と同じく main に入れる(`docs/workflow.md` §7)。harness へは、main で入った `harness:` のコミットを cherry-pick で移す。
- **main → harness の一方向**。main を harness にマージしない(プロジェクトの成果物が入る)。harness を main に取り込むこともしない
  (harness → main の取り込みは #61 が最後)。
- harness に入れるのは、キックオフの状態(brief・REQ・ADR・roadmap・設計書の骨格)とハーネス(作法・手順書・テンプレート・run.sh・check・CI)だけ。
  prompt・results・status の更新・コード・この文書・`scripts/tasks/harness-sync.sh` は入れない。

## 移していないものを知る

- roadmap の「フェーズ外作業」の表の「公開」の列: 種類が `ハーネス` の task は、作ったときに `未` にする(ほかの種類は `—`)。
- `scripts/run.sh harness-sync`(読むだけ。`logs/harness-sync.log`):
  1. 「公開」が `未` の task
  2. main の `harness:` コミットのうち、harness の祖先でもなく、harness 側に `(cherry picked from commit <hash>)` の trailer もないもの
     (task にしなかった小さなハーネスの変更も、ここで拾う)
- 公開の運用のための変更(この文書、`harness-sync`、「公開」の列)は、タイトルを `harness:` で始めない(`docs:` や `chore:`)。移す対象に出さないため。

## 移す

いつ移すかは人が決める(task の完了条件には、原則として含めない)。

1. `scripts/run.sh harness-sync` で移すものを確かめる
2. harness から切る: `git fetch origin && git worktree add -b harness-port/<slug> ../<repo>-port origin/harness`
   - `<slug>` は task の slug。task にしなかった変更をまとめるときは内容を表す slug
3. main のコミットを古い順に載せる: `git cherry-pick -x <hash>...`(`-x` で trailer が付き、`harness-sync` が移したと分かる)
4. 衝突とプロジェクト固有の内容を、汎用の形(キックオフの状態)に直す
   - main と harness で中身が違うファイル(README、roadmap、status、ci.sh、`.github/ci-areas` など)は衝突しやすい。harness 側の形に合わせる
   - 最上位の `README.md` はプロジェクトのもので、harness には移さない(`docs/workflow.md` §2「README.md」。task-20261206-readme-ownership)。
     ハーネスの説明は `docs/README.md`(文書の地図、ハーネスのもの)と `docs/workflow.md` にあるので、それらは移す
   - REQ、U-番号、このプロジェクトのファイル名などが例に入っていたら、汎用の例に書き換える
   - harness にないファイル(task の prompt など)への変更が混ざっていたら、その部分は外す
   - 直した内容は、cherry-pick のコミットに続けて別のコミットにする(何を直したかが PR で分かるように)
5. `scripts/run.sh ci` を通し、harness への PR を出す(`docs/procedures/open-pr.md`。base は `harness`)
   - タイトル: `harness: port <要約> (task-YYYYMMDD-<slug>)`。説明に、移した main のコミット(と PR 番号)と、直したことを書く
   - マージは人(squash)。squash の既定のメッセージは各コミットのメッセージを並べたもの(リポジトリの設定が `COMMIT_MESSAGES`。2026-12-05 に確認)なので、
     `-x` の trailer が harness のコミットに残る。**マージのときにメッセージから trailer を消さない**
6. マージされたら、main で roadmap の「公開」の列を、移した PR の番号にする(task の close の PR に含めてよい)
