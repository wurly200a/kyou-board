# task-20261206-deliverables 結果: 成果物定義(deliverables.md)を必須にする

- 期間: 2026-12-06 〜 2026-12-06
- prompt: `docs/prompts/task-20261206-deliverables.md`(Addendum の有無: なし)

## 要約

何を成果物として、どこに・いつ提供(更新)し、どう確かめるかを書く `docs/deliverables.md`(成果物定義)を、どのプロジェクトでも必須にした(#77)。
start-phase で prompt に「成果物の更新」を書き、close-phase で成果物定義に従って更新を確かめる。中身はプロジェクトが決め、ハーネスは仕組みだけを持つ。
このリポジトリには骨組みだけを置いた(未記入の警告が出る)。中身は phase04 の Step 1 で書く。

## PR

| 内容 | PR |
|---|---|
| prompt(wurly200a が 2026-12-06 にマージ) | #76 |
| 必須化と作法の書き足し(`harness:`。wurly200a が 2026-12-06 にマージ) | #77 |

## 判断と理由

- 何が成果物かはプロジェクトに依存するので、ハーネスの外(プロジェクトの文書)に置き、ハーネスは「書く・読む・確かめる」の仕組みだけにした(wurly200a の考えと回答、会話、2026-12-06)。
  ハーネスが成果物の種類を決めると、ほかのプロジェクトで使いにくくなる。
- どのプロジェクトでも必須にした。成果物が無いなら「無し」と理由を書く(wurly200a の回答、会話、2026-12-06)。必須にすることで、何を成果物にするかの判断を必ず通る。
  検査は `check.sh` の `harness_files`(`docs/brief.md` と同じ扱い)。`.harness/required-files` はプロジェクト固有の必須ファイルのためのもの。
- 必須にするとこのリポジトリの CI が落ちるので、#77 にキックオフ直後の形の骨組みを一緒に入れた(案 a。wurly200a の回答、会話、2026-12-06)。
  骨組みは harness ブランチに移す形と同じなので、移すときに直さずに済む。
- 未記入の印 `<!-- 未記入 -->` が残っていたら、check は警告を出す(エラーにはしない。wurly200a の回答、会話、2026-12-06)。骨組みのまま main に入れるため。
- prompt のやることに挙げていなかった `docs/prompts/_template.md` に「成果物の更新」の行を足した。start-phase で prompt に書く項目を増やしたので、テンプレートにも欄が要るため(#77 の説明に書き、wurly200a が #77 をマージ)。
- Release のタイミングも成果物定義に書く(wurly200a の回答、会話、2026-12-06)。このプロジェクトの今の定め(マイルストーンのタグ `m*`)を書くのは phase04。

## 確かめたこと

- #77 のブランチで `scripts/run.sh ci` が通った(check は `0 error(s), 1 warning(s)`。警告は `docs/deliverables.md: unfilled sections remain (<!-- 未記入 -->)`)。
- `docs/deliverables.md` を一時的に外して `scripts/run.sh check` を実行し、`ERROR: missing docs/deliverables.md` で失敗する(rc=1)ことを確かめた(確かめた後に戻した)。
- この close のブランチでも `scripts/run.sh ci` を通した。マージした人は `gh pr list --state merged --search "task-20261206-deliverables in:title" --json number,mergedBy` で確かめた。

## 問題・学び

- なし。

## 持ち越し

- このリポジトリの成果物定義の中身、組み立て・試し方のガイド(`docs/guide/`)、README の製品紹介、手元の esptool で書き込む道の ADR: phase04 の Step 1 以降(会話で合意、wurly200a、2026-12-06)。
  それまで check の未記入の警告が出続ける。
- harness ブランチへの公開: 「未」のまま閉じる(#77 のコミット 6c51a1c。`scripts/run.sh harness-sync` に出る。移すタイミングは wurly200a が決める)。
