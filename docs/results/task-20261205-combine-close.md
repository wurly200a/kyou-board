# task-20261205-combine-close 結果: ハーネス以外の task で、作業の PR に close を含めてよい場合を決める

- 期間: 2026-12-05 〜 2026-12-05
- prompt: `docs/prompts/task-20261205-combine-close.md`(Addendum の有無: なし)

## 要約

フェーズ外作業(task)で、種類がハーネスでなく、作業が 1 PR で済み、マージ後に確かめることがなければ、
作業の PR に close(results・roadmap・status)を含めてよいことにした(`docs/procedures/task.md`「作業の PR に close を含める場合」、workflow.md §1)。

## PR

| 内容 | PR |
|---|---|
| prompt | #67 |
| 作法の書き足し(`harness:`) | #68 |

## 判断と理由

- ハーネスの task は対象外にした。ハーネスの変更とプロジェクトの記録を 1 つの PR に混ぜない(workflow.md §7)。
  このプロジェクトでは、混ぜると harness ブランチに移すときに results がそのまま追加されてしまう(`docs/harness-publishing.md`)。
- 作業が 1 PR で、マージ後に確かめることがない場合に限った。results はマージ後の状態の記録なので、マージ後の確認があるなら close を分ける。
- prompt と close をまとめることは範囲外にした(契約の承認が作業より先、という順序が崩れるため)。

## 確かめたこと

- #67・#68 のブランチで `scripts/run.sh ci` が通った。この close のブランチでも通した。

## 問題・学び

- なし。この task 自身は種類がハーネスなので、決めた規則どおり close を別の PR にした。

## 持ち越し

- harness ブランチへの公開: 「未」のまま閉じる(#68 のコミット ce46f55。`scripts/run.sh harness-sync` に出る)。
