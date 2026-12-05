# task-20261205-harness-from-main 結果: ハーネスの変更を main に先に入れ、harness へは main から一方向に移す

- 期間: 2026-12-05 〜 2026-12-05
- prompt: `docs/prompts/task-20261205-harness-from-main.md`(Addendum の有無: あり。#62 での回答と範囲の変更)

## 要約

ハーネスの変更は、ほかの作業と同じく main から切った `harness-change/<slug>` で main に入れるようにした(汎用の作法。#64)。
harness ブランチへの公開はこのプロジェクト固有の運用とし、`docs/harness-publishing.md` と `scripts/run.sh harness-sync` を main にだけ置いた(#63)。
最初の移しとして #64 を `cherry-pick -x` で harness に入れた(#65)。

## PR

| 内容 | PR |
|---|---|
| prompt | #62 |
| Addendum、公開の手順(`docs/harness-publishing.md`)、`harness-sync`、roadmap の「種類」「公開」の列 | #63 |
| 汎用の書き換え(`harness:`。workflow.md §7 ほか) | #64 |
| harness への最初の移し(base: harness) | #65 |

## 判断と理由

- **公開の手順を汎用のハーネスに入れない**(人の判断、#62)。harness の公開はこのプロジェクトだけの事情で、ハーネスを使うほかのプロジェクトには不要。
  汎用の側には、task がハーネスの改善だと識別できる「種類」の列だけを入れた。
- **PR を 2 本に分けた**(#63 と #64)。harness に移す `harness:` のコミットに、task の Addendum や公開の手順(main にだけ置くもの)を混ぜないため。
  公開の運用のための変更は `harness:` で始めない(`harness-sync` の対象にしない)。
- **移していないものの管理は roadmap の task の表で行う**(人の判断)。「公開」の列(`—` / `未` / 移した PR)はこのプロジェクト固有の列で、
  check が最後の列を状態として読むので「状態」の前に置いた。task にしなかった小さな変更は、`harness-sync` が `harness:` のコミットを走査して拾う。
- **`harness-sync` の起点を #61 のマージコミット(334b852)にした**。起点なしで実行すると #29 が「未移行」と出た。
  #29 は harness #28 を main に squash で取り込んだもので、harness の祖先にならないが、中身は harness に入っている。
- prompt にあった「ハーネス専用のファイルの main と harness の差を出す」はやめた(Addendum)。harness 側は汎用の形に直すので、差が出続けて役に立たない。

## 確かめたこと

- #63・#64・#65 の各ブランチで `scripts/run.sh ci` が通った。
- #65 は衝突なく cherry-pick でき、差分にプロジェクト固有の内容はなかった(workflow.md の `task-20261205-offphase-work` / `U-15` の行は #60 からある架空の例)。
- #65 の squash のコミットに `(cherry picked from commit 67d1f0c…)` の trailer が残った(リポジトリの squash のメッセージの既定が `COMMIT_MESSAGES`)。
- マージ後の main で `scripts/run.sh harness-sync`: 未移行のコミットは 0。この close で「公開」を #65 にしたので、task も出なくなる。

## 問題・学び

- コミットが 1 つの PR を squash すると、main のコミットのタイトルは PR のタイトルではなくコミットのタイトルになる(設定 `COMMIT_OR_PR_TITLE`)。
  そのため、#64 の main のコミットには `(task-20261205-harness-from-main)` が付いていない。閉じるときの PR の一覧は PR のタイトルで検索するので困らない。
- 当初の計画(prompt)では cherry-pick の手順を workflow.md に書く予定だったが、prompt の PR のレビューで「公開はこのプロジェクト固有」と分かり、範囲を変えた。
  ハーネスの改善では、変えたいものが汎用の作法か、このプロジェクトの事情かを prompt の段階で分けておくとよい。

## 持ち越し

- U-15: 汎用のハーネスでは merge commit を使わなくなった。workflow.md §7「リポジトリの設定」の「Allow merge commits を有効」と、
  `repo-settings.sh` のその確認、harness ブランチの保護の確認を見直すか(#64 で人に確認を頼み、変えずに残した)。
