# Phase 02 結果: 設計書の PDF 化と Release、要件の突き合わせ

- 期間: 2026-11-28 〜 2026-11-29
- prompt: `docs/prompts/phase02.md`(Addendum の有無: あり。2026-11-28 Step 0 の承認)

## Step 0 の結果

調査日: 2026-11-28。出し直しは `scripts/run.sh probe-doc-images` / `probe-doc-engines` / `probe-doc-image-build`。
変換の入力は `book.yaml` の全章(261 行)と、境界の確認用サンプル `scripts/probe/doc-edge-cases.md`(長い段落・URL・表・長いコード行)。
PDF とページ画像は `captures/phase02/engines/`(git 管理外)。

### 調査 1: 公開イメージ(pandoc 公式、2026-11-17 作成)

| イメージ | サイズ(展開後) | 中身 | 日本語フォント |
|---|---|---|---|
| `pandoc/latex` | 550MB | pandoc 3.14、TeX Live 2026(lualatex・xelatex)。luatex-ja・xeCJK なし | なし |
| `pandoc/extra` | 1.1GB | 上に加えて luatex-ja あり | なし |
| `pandoc/typst` | 306MB | pandoc 3.14、typst 0.15.1 | なし |
| `pandoc/core` | 248MB | pandoc 3.14 のみ | なし |

- どれも Alpine。日本語フォントは自分で足す必要がある
- `pandoc/typst:3.14` は `latest` と同じイメージ(digest `sha256:a4638042…`)。版を固定するタグがある

### 調査 2: 3 方式で変換した結果

| 候補 | イメージ(フォント込み) | 足したもの | 変換時間 | ページ | 結果 |
|---|---|---|---|---|---|
| A. pandoc + LuaLaTeX(luatex-ja、ltjsarticle) | 1.2GB | `tlmgr install haranoaji`(+62.5MB) | 24.7s | 8 | 組版はきれい。**コードブロックの長い行が紙の外にはみ出す**。URL を含む段落で字間が大きく空く |
| B. pandoc + WeasyPrint(HTML → PDF) | 411MB | `weasyprint`(+78.3MB)、`font-noto-cjk`(+93.3MB) | 2.9s | 8 | 折り返し・禁則は良い。見た目は CSS 次第(表の罫線、等幅フォントを自分で用意する必要あり。今回はコードが等幅にならなかった) |
| C. pandoc + Typst | 394MB | `font-noto-cjk`(+93.3MB) | **0.7s** | 9 | 日本語・禁則・URL・長いコード行の折り返しは良い。既定では**表のセルが中央揃え・両端揃え**で字間が空く → 5 行のヘッダ(`scripts/probe/doc-typst-header.typ`)で左揃え・両端揃えなしにして解消 |

- A は最初、Noto CJK を指定しても失敗した(luatex-ja が既定の和文フォント「原ノ味」を必ず読みにいく)。`haranoaji` を入れて解決
- 変換時間は手元(コンテナ起動込み)。A は LuaTeX のフォントキャッシュが毎回空(`HOME=/tmp`)のため遅い
- フォントのライセンス: Noto Sans CJK・原ノ味とも SIL OFL 1.1(PDF への埋め込み可)。Typst は Apache-2.0(各プロジェクトの公開情報による。イメージ内の LICENSE ファイルは未確認。Step 1 で確かめる)

### 調査 3: 文書用イメージの作り方

- C の派生イメージ(`pandoc/typst:3.14` + `apk add font-noto-cjk`)は、ベースを取得済みならキャッシュなしで **6s** で作れる(Alpine 3.24.4、font-noto-cjk 88MiB)
- → ghcr にイメージを公開しなくても、リポジトリの Dockerfile から毎回 `docker build` すれば足りる(手元はキャッシュが効く。CI はベース 306MB の取得 + 6s)

### 調査 4: トレーサビリティの材料(現状)

| 材料 | 形 | 現状 |
|---|---|---|
| REQ | front matter の `id`・`title`・`state`・`phase` | 18 件(planned 12、verified 6) |
| 設計書 | front matter の `reqs: [REQ-…]`、`state:` | 11 章。draft 8、agreed 3 |
| テスト | GoogleTest のスイート名 `ReqNNN_…`(`host/tests/*.cpp`) | `Req101_HelloMessage`、`Req102_HelloMessage` |
| results | `../requirements/REQ-xxx.md` へのリンク | phase01・01a・01b |

- 読み取りは `check.sh` の `fm`(front matter の値の取得)と grep で足りる。文書用イメージに Python などは要らない

### 決めること(選択肢と推奨)

1. **PDF エンジン** — 推奨: **C. Typst**
   - 理由: 日本語がそのまま正しく出る、変換が速い(0.7s)、イメージが小さい(394MB)。A はコードのはみ出しと字間の対策が要り、イメージが 1.2GB。B は CSS を自分で整える量が多い
   - 懸念: pandoc の Typst 出力は LaTeX 出力より新しく、細かい見た目の調整は Typst のヘッダで行う。困ったときは同じ Markdown から A/B に切り替えられる(下の 2 のとおり、入力は素の Markdown にしておく)
   - 新しい ADR(ADR-0012)に書く。ADR-0008(pandoc・別コンテナ)はそのまま有効
2. **表紙・メタデータと「未確定」の印** — 推奨: **前処理で素の Markdown にする**
   - doc タスクが各章の front matter を外し、`state: draft` の章は見出しの直後に「未確定(draft)」の注記を入れる
   - 表紙: タイトル、生成日時、git ハッシュ(`git describe --always --dirty`)、REQ の状態集計の表
   - エンジン固有の書き方(Typst のコード)は見た目の調整のヘッダだけにする(エンジンを変えやすくする)
3. **トレーサビリティの章** — 推奨: 列は「REQ・タイトル・状態・フェーズ・設計書の章・テスト・results」
   - 要求一覧の章: REQ・タイトル・状態・フェーズ(状態ごとの件数も)
   - 警告にするずれ(CI では失敗にしない): implemented / verified なのにテストも results もない、planned 以上なのに設計書の章がない、
     設計書の `reqs:` やテスト名が存在しない REQ を指している
4. **図(mermaid)** — 推奨: **今回は扱わない**。設計書に図はまだない。必要になったら、図を SVG に変換する手順を足す(mermaid-cli は Chromium を含み大きいので、その時に測って決める)。[REQ-108](../requirements/REQ-108.md) の未確定事項に残す
5. **doc・trace のタスクと CI・Release の置き場所(phase か harness か)** — 推奨: **phase の作業として main に入れる**
   - 理由: phase01a でもプロジェクト固有のタスク(build・test・sim-test)を phase で足している。harness 経由だと Step ごとに PR が倍(harness-change → harness → main)になる
   - ただし doc・trace・生成スクリプトは `book.yaml`・REQ・`reqs:` というハーネスの作法だけに依存していて、他のプロジェクトでも使える。
     close-phase で「harness に移す候補」として results に書く
   - 逆に harness に入れる場合は、`check.sh` の `fm` を `scripts/lib/` に出して共有するところから harness で行う
6. **Release の動作確認** — 推奨: **`workflow_dispatch` で下書き(draft)の Release を作って確かめ、確かめたら消す**
   - 下書きの Release はリポジトリの書き込み権限がある人にしか見えない。タグを打たないので、タグの一覧も汚れない
   - タグ(`m*`)での起動は本番の `m1` で初めて動く。トリガー以外の処理は dispatch と同じジョブにする

### 作業計画(Step 1 以降)

| Step | 内容 | マージ条件 | 依存 |
|---|---|---|---|
| 1 | 文書用イメージ(`docker/doc/Dockerfile`: `pandoc/typst:3.14` + Noto CJK)、`scripts/lib/doc.sh`(`in_doc`)、`scripts/tasks/doc.sh`(前処理 → `build/doc/kyou-board-architecture.pdf`)、表紙・draft の印、Typst のヘッダ。ADR-0012 | 追加のみ(新しいタスク。`ci` からは呼ばない) | なし |
| 2 | 生成スクリプト(`build/doc/01-requirements.md`、`build/doc/10-traceability.md`)と doc への差し込み、ずれを警告で出す `trace` タスク | 追加のみ(`ci` からは呼ばない) | 1 |
| 3 | `ci.sh`・`ci.yml` に doc・trace のステップ、PDF とファームウェアを artifact に | 動作変更(PR の CI で artifact に PDF ができる) | 1(2 がマージ済みならその内容も入る) |
| 4(承認) | `release.yml`(タグ `m*` と `workflow_dispatch`。`ci.yml` を `workflow_call` で呼び、PDF とファームウェアを Release に添付。dispatch では draft) | 動作変更(タグか手動起動でしか動かない) | 3 |
| 5 | 設計書(`08-build-test-ci.md` のコンテナ表・タスク・成果物)、`.vscode/tasks.json` に doc・trace、[REQ-108](../requirements/REQ-108.md) の状態と未確定事項 | 文書のみ | 1〜4 |

- 順序: 1 をマージ → 2 と 3 は main から並べて作れる(どちらも 1 にだけ依存)→ 3 のマージ後に 4 → 最後に 5。積むのは最大 1 段
- Step は 5 つ、成果物は「設計書 PDF とその配布」の 1 つなので、**分割しない**

## 要約

- `scripts/run.sh doc` で、設計書を `book.yaml` の順に 1 つの PDF(pandoc + Typst、日本語は Noto CJK)にできる。表紙に生成日時・git・REQ 状態集計、draft の章に「未確定」の印
- `scripts/run.sh trace` で要求一覧とトレーサビリティの章を生成し、ずれを警告で出す。CI の実行ごとに PDF とファームウェアが artifact に残り、`release.yml` でタグ(`m*`)の Release に添付する

## PR

| Step | PR | マージ条件 |
|---|---|---|
| prompt | #13 | 文書のみ |
| Step 0 | #14 | 文書のみ |
| Step 1 | #15 | 追加のみ |
| Step 2 | #16(Step 1 のブランチへ)→ #19(main へ入れ直し) | 追加のみ |
| Step 3 | #21 | 動作変更 |
| Step 4 | #24 | 動作変更(タグ `m*` の push か手動実行でしか動かない) |
| Step 5 | #25 | 文書のみ |
| close | (この PR) | 文書のみ |

ハーネスの PR(このフェーズの間): #17(PR の説明の形)→ #20 で main へ、#22(status.md の形、フェーズ未割当の課題)→ #23 で main へ。

## REQ 達成状況

| REQ | 結果状態 | 根拠(テスト名・確認手順・ログ) |
|---|---|---|
| [REQ-108](../requirements/REQ-108.md) | implemented | PDF: `scripts/run.sh doc`(`captures/phase02/step1/`、`step2/` のページ画像)。生成の章: `scripts/run.sh trace`(わざとずらした入力で 4 種の警告、`captures/phase02/step2/trace-with-drift.log`)。artifact: #21 の CI(run 46155066664)。Release: 手動実行の draft(run 46157459847、`captures/phase02/step4/`)。**タグでの Release は `m1` で確認して verified にする**(U-11) |

## 判断と理由

- PDF エンジンは Typst(ADR-0012)。3 方式を実際に変換して比べた(Step 0 の結果、`docs/images/phase02/engine-*.png`)。LaTeX はコードがはみ出し、WeasyPrint は CSS の作り込みが要った
- 入力は素の Markdown にし、エンジン固有の書き方は `docker/doc/header.typ` だけに置く(エンジンを変えやすくする)
- 文書用イメージは公開せず、実行時に `docker build`(キャッシュなしで約 6 秒)
- 表のセルの章名は先頭の番号を外す。Typst がセル内の「9. …」を番号付きリストとして読むため(Step 2 で発見)
- CI の doc を別ジョブにして並列にするかは、#21 の計測(doc 11 秒 / 全体 約 3.5 分)から見送った(U-8)
- Release の確認は、手動実行の draft で行った(タグを汚さない。`workflow_dispatch` は既定のブランチにある workflow しか使えないので、マージ後に確認した)

## 設計書・文書の更新

- 更新: `docs/architecture/08-build-test-ci.md`、`01-requirements.md`、`10-traceability.md`、`09-decisions.md`(ADR-0012 の行)、ADR-0012、`.vscode/tasks.json`
- 未反映: なし([REQ-108](../requirements/REQ-108.md) は 08 章に反映済み)。trace が出した既存のずれ([REQ-002](../requirements/REQ-002.md) の章がない)は U-7

## 新規提案 REQ

- なし

## 証拠

- コミットした証拠: `docs/images/phase02/engine-latex-edge.png`、`engine-weasyprint-edge.png`、`engine-typst-edge-1.png`、`engine-typst-edge-2.png`(境界の確認用サンプルを 3 方式で変換したページ。エンジンを選んだ根拠)
- `captures/phase02/engines/`: 3 方式の PDF とページ画像(git 管理外)
- `captures/phase02/step1/`、`step2/`: doc の PDF とページ画像、わざとずらした入力での trace の警告(`trace-with-drift.log`)
- `captures/phase02/step4/`: 手動実行の draft の Release(run 46157459847、2026-11-29)の添付ファイルと `release.json`。
  PDF(10 ページ、表紙に git `1088c0b`)と zip(`kyou-board.bin`、`bootloader/`、`partition_table/`、`flasher_args.json`)。タグは作られず、確認後に draft を削除した
- 出し直しに使うスクリプト: `scripts/tasks/probe-doc-images.sh`、`scripts/tasks/probe-doc-engines.sh`、`scripts/tasks/probe-doc-image-build.sh`、`scripts/probe/`

## 問題・学び

- **#16(Step 2)が main に入らなかった**: Step 1 のブランチの上に積んだ #16 が、#15 のマージ後に Step 1 のブランチへマージされた。
  原因は、リポジトリの設定が workflow.md §7「リポジトリの設定」と違うこと(2026-11-29 に `gh api` で確認: `delete_branch_on_merge=false`、`allow_rebase_merge=true`)。
  前のブランチが消えないので、#16 の base が main に付け替わらなかった。cherry-pick で #19 として入れ直した。設定は人が直す(U-10)
- #15 は squash ではなくマージコミットで入った(中身は同じ。実害なし)
- Step 0 の承認の Addendum を、#14 のマージ前に足せなかった(返答より先にマージされた)。Step 1 の PR(#15)で追記した
- Typst: 表のセルで両端揃えが効いて字間が空く(`#show table.cell: set par(justify: false)` で解消)。セル内の「数字. 」は番号付きリストになる
- LuaLaTeX(luatex-ja)は Noto CJK を指定しても既定の和文フォント(原ノ味)を読みにいき、入れないと失敗する

### ハーネスの観点

- PR: 9 本(prompt、Step 0〜5、Step 2 の入れ直し、close。最大の差分 +241 行(#14)、積んだ段数の最大 1)。このほかハーネス 2 本 + main への取り込み 2 本(#18 は作り直しで閉じた)
- マージ待ちで止まった回数: 7 回(prompt、Step 0、Step 1+2、Step 3、Step 4、Step 5、close)。長かったもの: なし
- 承認ゲート以外で人の介入が必要だった場面: PR の説明の英日の書き方のずれ(#17)、harness → main の PR の作り方(#18 を #20 に作り直し、#23 は衝突のためマージ用のブランチ)、status.md の形が kybotos と違う(#22)、CI の doc の並列化の質問(#21、計測して見送り)
- 手順書どおりにいかなかった箇所: open-pr の「積む」(前のブランチが消えず #16 の付け替えが起きなかった)、start-phase の Step 0 の Addendum(マージが先)
- ハーネスに反映したこと: #17(PR の説明の形)、#22(status.md を日付ごとのスナップショットに、roadmap に「フェーズ未割当の課題」)
- 反映しなかった改善候補: harness 運用を任意として書く・衝突時のマージ用ブランチを明記する(U-12、この close の後に対応)、doc・trace を harness に移す(U-9)、CI の doc の別ジョブ(U-8)

## 次フェーズへの申し送り

- phase03(表示・画面スナップショット・回路図): 画面スナップショットと回路図は設計書の自動生成の章として `book.yaml`・`doc` に足す。kicad-cli のイメージ(U-3)。文書系のジョブを分けるかを測り直す(U-8)
- [REQ-108](../requirements/REQ-108.md) のタグでの Release は `m1` で確認(U-11)
- リポジトリの設定を workflow.md §7 に合わせる(U-10、人)
