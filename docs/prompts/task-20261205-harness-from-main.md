# task-20261205-harness-from-main: ハーネスの変更を main に先に入れ、harness へは main から一方向に移す

- 作成日: 2026-12-05
- 種類: ハーネスの改善
- 出所: 会話(2026-12-05)。#60(フェーズ外作業の追加)の検討中に、harness で始めるハーネスの改善と、main にだけ置く task の記録が噛み合わないと分かった
- 関係する REQ: なし

## 目的

ハーネスの変更を、ほかの作業と同じく main への PR で入れる。harness ブランチは「ハーネスの最新版を公開するブランチ」とし、
main で入ったハーネスの変更だけを cherry-pick で受け取る(main → harness の一方向)。
これで、ハーネスの改善もフェーズ外作業として main だけで契約・作業・記録が完結する。

## 前提・既知の事実

- harness ブランチの目的は、ほかのプロジェクトにこのハーネスを導入できるよう、ハーネスだけの最新の状態を公開すること(人の説明、2026-12-05)。
- 今の作法(`docs/workflow.md` §7「任意: harness ブランチを持つ運用」)は逆向き: `harness-change/<slug>` → harness(squash)→ main(merge commit。衝突は `merge/<slug>` で main 側で解決)。
- harness → main の取り込みは #61(#59・#60)を最後にする(人の合意、2026-12-05)。この時点で harness の内容はすべて main に入っている。
- main を harness にマージすると、プロジェクトの成果物(REQ、prompt・results、コード)が harness に入る。したがって移す方法は cherry-pick になる。
- main と harness で中身が違うファイル(README、roadmap、status、ci.sh、`.github/ci-areas` など)に触るコミットは、cherry-pick で衝突しうる。
  解決は harness 側で、キックオフの状態(汎用の形)に合わせて行う。
- main の CI は harness への push と PR でも回る(`.github/workflows/ci.yml` の `branches: [main, harness]` と `pull_request`)。
- harness に触れている文書・スクリプト: `AGENTS.md`、`README.md`、`docs/workflow.md`(§7 ほか)、`docs/procedures/`(task・open-pr・close-phase・kickoff)、
  `scripts/tasks/repo-settings.sh`、`scripts/tasks/check.sh`、`contrib/harness-adoption/harness-adoption.md`。

## やること

1. 作法の書き換え(ブランチ: main から `harness-change/harness-from-main`、PR の base: main)
   - `docs/workflow.md` §7:
     - ハーネスの変更は、harness ブランチの有無に関係なく `harness-change/<slug>`(main から切る)→ main(squash)。
     - 「任意: harness ブランチを持つ運用」を「任意: harness ブランチでハーネスを公開する」に書き換える。
       main の `harness:` コミットを、harness から切った `harness-port/<slug>` に `git cherry-pick -x` で載せ、harness への PR(squash)にする。
       衝突とプロジェクト固有の内容(U 番号、REQ、このプロジェクトのファイル名など)は、この PR で汎用の形に直す。
     - `merge/<slug>`、harness → main の取り込み、merge commit の規則を消す。ブランチ名の表と図を合わせる。
     - main から harness へは取り込まない(マージしない)ことを明記する。
   - ハーネスの変更では、例を汎用に書く(移すときの手間を減らす)。
   - `AGENTS.md`、`docs/procedures/task.md`(prompt を main から読む回避策を消す)、`open-pr.md`、`close-phase.md`、`kickoff.md`、`README.md` を合わせる。
   - 完了確認: `scripts/run.sh ci` が通る。`harness` を検索して、古い向きの記述が残っていない。
2. 移していない差分の一覧(作るかどうかは、この prompt の PR で人が決める。作らない場合はこの項目を Addendum で外す。ブランチ: 1 と同じか別の `harness-change/<slug>`、base: main)
   - `scripts/run.sh harness-sync`: main の `harness:` コミットのうち、harness に `(cherry picked from commit <hash>)` の trailer がないものを一覧にする。
     加えて、ハーネス専用のファイル(手順書、テンプレート、run.sh、check.sh など。一覧は `.harness/` に置く)の main と harness の差を示す。
   - 読むだけで、ブランチは変えない。
   - 完了確認: 今の状態で実行し、1 のコミットが「未移行」として出る。
3. harness への最初の移し(ブランチ: origin/harness から `harness-port/harness-from-main`、PR の base: harness)
   - 1(と 2)の main のコミットを `git cherry-pick -x` で載せ、衝突とプロジェクト固有の内容を直す。
   - 完了確認: harness への PR で CI が通る。2 を作った場合は、移した後に `harness-sync` で「未移行」が消える。

## 完了条件

- 作法の書き換えが main に入っている。
- 最初の移し(3)が harness に入っている。
- `scripts/run.sh ci` が main で通る。

## 範囲外

- harness をファイルの一覧から自動で生成する仕組み(README・roadmap などはキックオフの状態の別版が要るため、今回は cherry-pick で始める)。
- trace・doc を harness に移すか(U-9)。
- 過去の prompt・results・status の記述(当時の向きで書かれたもの)の書き換え。

<!-- 承認(確定)後は本文を書き換えない。範囲の変更は Addendum として末尾に追記する -->

## Addendum 2026-12-05: prompt の PR(#62)での回答と、範囲の変更

- 移すブランチの名前は `harness-port/<slug>` でよい(人の回答)。
- **harness の公開はこのプロジェクト固有の運用**(人の回答)。このハーネスを使うほかのプロジェクトには不要なので、
  harness 側(汎用の作法)には、task がハーネスの改善だと識別できること(roadmap の表の「種類」の列)までを入れ、公開の手順は入れない。
  - やること 1 を変える: workflow.md §7 には cherry-pick での移し方を書かない。「任意: harness ブランチを持つ運用」の節、
    `merge/<slug>`、merge commit での取り込みは消し、ハーネスの変更は常に main から切った `harness-change/<slug>` → main とする。
    roadmap の「フェーズ外作業」の表に「種類」の列を足す(プロジェクトが列を足すときは「状態」の前に)。
  - 公開の手順は main にだけ置く `docs/harness-publishing.md` に書く。roadmap の表の説明から指す。
    この文書、`harness-sync`、roadmap の「公開」の列の変更は `harness:` で始めない PR にする(移す対象にしない)。
- やること 2 は作る。管理はフェーズ外作業の一覧で行う(人の回答)。
  - roadmap の表に、このプロジェクト固有の「公開」の列(`—` / `未` / 移した PR の番号)を足す(人の同意)。
  - `scripts/run.sh harness-sync`(main にだけ置く)は、(1) 種類が `ハーネス` で公開が `未` の task、
    (2) task にしなかった小さな変更も拾うため、main の `harness:` コミットのうち harness の祖先でなく、harness 側に
    `(cherry picked from commit <hash>)` の trailer もないもの、を一覧にする(人の同意)。
  - prompt にあった「ハーネス専用のファイルの main と harness の差」は出さない(harness 側は汎用の形に直すので、差が出続けて役に立たない)。
- 移す単位は task ごとに 1 本の `harness-port/<task の slug>`。task にしなかった小さな変更は何件かまとめて 1 本にしてよい。
- PR の分け方: 汎用の書き換え(`harness-change/harness-from-main`、`harness:`)と、このプロジェクト固有の部分(`t/harness-from-main/publishing`。この Addendum を含む)の 2 本にする。
