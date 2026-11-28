# Phase 02 結果: 設計書の PDF 化と Release、要件の突き合わせ

- 期間: 2026-11-28 〜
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

## PR

| Step | PR | マージ条件 |
|---|---|---|
| prompt | #13 | 文書のみ |
| Step 0 | #14 | 文書のみ |
| Step 1 | #15 | 追加のみ |
| Step 2 | #16(Step 1 のブランチへ)→ #19(main へ入れ直し) | 追加のみ |
| Step 3 | #21 | 動作変更 |
| Step 4 | #24 | 動作変更(タグ `m*` の push か手動実行でしか動かない) |
| Step 5 | (この PR) | 文書のみ |

## REQ 達成状況

## 判断と理由

## 設計書・文書の更新

## 新規提案 REQ

## 証拠

- `captures/phase02/engines/`: 3 方式の PDF とページ画像(git 管理外)
- `captures/phase02/step1/`、`step2/`: doc の PDF とページ画像、わざとずらした入力での trace の警告(`trace-with-drift.log`)
- `captures/phase02/step4/`: 手動実行の draft の Release(run 46157459847、2026-11-29)の添付ファイルと `release.json`。
  PDF(10 ページ、表紙に git `1088c0b`)と zip(`kyou-board.bin`、`bootloader/`、`partition_table/`、`flasher_args.json`)。タグは作られず、確認後に draft を削除した
- 出し直しに使うスクリプト: `scripts/tasks/probe-doc-images.sh`、`scripts/tasks/probe-doc-engines.sh`、`scripts/tasks/probe-doc-image-build.sh`、`scripts/probe/`

## 問題・学び

### ハーネスの観点

## 次フェーズへの申し送り
