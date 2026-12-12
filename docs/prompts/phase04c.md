# Phase 04c: 回路図の設計書への取り込みと、ガイドの接続表の切り替え

- 作成日: 2026-12-12
- 対象 REQ: [REQ-112](../requirements/REQ-112.md)(受け入れ基準の 2 つ目「回路図の PDF/SVG が設計書に自動で取り込まれる」と 3 つ目「wiring.md と食い違いがない」)
- 設計書更新範囲: `docs/architecture/04-hardware.md`(回路図の画像)、`docs/architecture/08-build-test-ci.md`(タスク、CI の領域 `hw`)、ADR(回路図の画像のコミット。[ADR-0015](../adr/0015-committed-screen-snapshots.md) と同じ形なら、その旨を書く)
- 成果物の更新: 設計書 PDF(回路図が入る。Release は `m1`)、組み立て・試し方のガイド(`docs/guide/assemble.md` の「接続の表」の正を回路図に切り替える)
- 親フェーズ: `docs/prompts/phase04.md`(Step 0 の結果: `docs/results/phase04.md`)

## 目的

回路図の画像を設計書の PDF に自動で入れ、ガイドの接続表を回路図から作る。回路図・設計書・ガイド・wiring.md の接続が食い違わないことを CI で確かめられるようにする。
これで [REQ-112](../requirements/REQ-112.md) の受け入れ基準をすべて満たし、親の phase04 を閉じる。

## 前提・既知の事実

- 親の Step 0 で決まったこと(`docs/prompts/phase04.md` の Addendum 2026-12-06):
  - 回路図の SVG は、画面スナップショットと同じく、日時を消してコミットする(例: `docs/images/schematic/`)。`doc` ジョブは KiCad のイメージを取らずに済む([ADR-0015](../adr/0015-committed-screen-snapshots.md) の形)
  - CI の `hw` ジョブに `schematic-check`(コミット済みの SVG が今の回路図と同じか)を足す
  - ガイドの接続表は、ネットリストから生成し、生成した表もコミットして CI で一致を確かめる。wiring.md(物理的な配置。列・段)との突き合わせは人が見る
  - U-8 は閉じる。`hw` の時間を測って書く
- phase04b でできたこと(`docs/results/phase04b.md`):
  - 回路図 `docs/hw/kicad/kyou-board.kicad_sch`(U1 = ESP32-DevKitC、J1 = OLED の 4 ピンのコネクタ)。正は `.kicad_sch`
  - タスク `erc`、`schematic`(PDF・SVG・ネットリストを `build/hw/` に)。`scripts/lib/kicad.sh` の `in_kicad`([ADR-0016](../adr/0016-kicad-runtime-and-symbols.md))
  - CI の領域 `hw`(`docs/hw/kicad/`)とジョブ `hw`(イメージの取得 19 秒、`erc` 9 秒。#101)
  - ネットリスト: `+3V3 = J1.2, U1.1` / `SCL = J1.3, U1.36` / `SDA = J1.4, U1.37` / `GND = J1.1, U1.14, U1.32, U1.38`
- 回路図の出力(phase04 の調査 5): SVG は `<title>` の中の日時以外は決定的。今の文書用イメージ(pandoc + Typst)で SVG をそのまま PDF に入れられる(0.74 秒)。
  図面の枠(A4)ごとだとページの中で小さい。`kicad-cli sch export svg` には `--exclude-drawing-sheet`、`--black-and-white`、`--no-background-color` がある
- ガイドの今の接続表(`docs/guide/assemble.md`「接続の表」): OLED のピン、ブレッドボードの線の経路(例: `g4 → e14`)、ESP32 のピンの 3 列。正は `docs/hw/wiring.md` と書いてある。
  線の経路は物理的な配置なので、ネットリストには無い
- 画面スナップショットの形([ADR-0015](../adr/0015-committed-screen-snapshots.md)): `snapshot` がコミットする画像を描き直し、`snapshot-check` が今のソースと同じかを確かめる
- U-17(`check` で `areas` の outputs を検査する、ハーネスの改善候補)は人の判断のまま。このフェーズでは扱わない

## Step 0: 残りの確認(ここまでやって止まる)

- 確かめること
  - SVG の出力の形(図面の枠を入れるか、白黒か、背景)と、PDF の中での見え方。日時の消し方
  - コミットする場所とファイル名、`schematic` タスクとの関係(コミットする画像を書くタスクと、`build/hw/` に出すタスクを分けるか)
  - `schematic-check` を `hw` ジョブに置くときの CI の領域(コミットした SVG の場所も `hw` に入れるか)
  - ガイドの接続表の生成: 表の形(回路図から分かる列と、wiring.md から写す列をどう分けるか)、生成先(ガイドに埋め込むか、別のファイルにするか)、生成のスクリプトの置き場所と言語
  - 「wiring.md と食い違いがない」を何で確かめるか(機械でできる範囲と、人が見る範囲)
- 結果は `docs/results/phase04c.md` の「Step 0 の結果」に書き、作業計画(Step ごとにマージ条件と依存する Step)を確定する
- PR を出して承認を待つ(マージが承認)

<!-- 以下は見込み。Step 0 の作業計画で確定する -->

## Step 1: 回路図の SVG のコミットと設計書への取り込み

- やること: SVG を書くタスクと `schematic-check`、`04-hardware.md` への画像、CI の `hw` に `schematic-check`、ADR
- マージ条件: 動作変更(PDF に回路図が入る。CI で SVG と回路図の一致を確かめる)
- 完了確認: CI の artifact の PDF に回路図が入っている

## Step 2: ガイドの接続表を回路図から生成する

- やること: ネットリストから接続表を生成するタスクと、一致の検査(CI)。ガイドの接続表の正を回路図に切り替える。U-8 を閉じる。`08-build-test-ci.md`、[REQ-112](../requirements/REQ-112.md) の状態
- マージ条件: 動作変更 + 文書
- 完了確認: `scripts/run.sh ci` と GitHub Actions が通る。回路図を変えると、検査が食い違いを見つける

## 完了条件

- 対象 REQ の受け入れ基準([REQ-112](../requirements/REQ-112.md)):
  - 回路図の PDF/SVG が設計書に自動で取り込まれる
  - wiring.md(ブレッドボード配置)と食い違いがない
- ガイドの接続表が回路図から作られ、CI で一致を確かめている
- `scripts/run.sh ci` が手元で通り、GitHub Actions も通る
- 親の phase04 を閉じる(04a〜04c がすべて done)

## 範囲外

- ボタン・LED(phase05、[REQ-107](../requirements/REQ-107.md))
- U-17(ハーネスの改善候補)
- 基板(M2)

<!-- 承認(確定)後は本文を書き換えない。範囲の変更・Step 0 の承認内容は Addendum として末尾に追記する。
     形: ## Addendum YYYY-MM-DD: <見出し> の下に箇条書き。回答・承認は「(<ユーザー名> の回答、#<PR> のコメント、YYYY-MM-DD)」のように、
     @ を付けないユーザー名と根拠を書く(docs/workflow.md §2「人の書き方」) -->

## Addendum 2026-12-12: Step 0 の承認

- wurly200a が #104 をマージ(2026-12-12)。`docs/results/phase04c.md`「Step 0 の結果」の推奨 1〜7 と作業計画(Step 2 つ)のとおりに進める
  - SVG は枠なし・背景なしで出し、絵のある範囲に切り詰め、日時を消してコミット(`docs/images/schematic/kyou-board.svg`)。`schematic-check` を `hw` ジョブに
  - OLED にピン名(GND、VCC、SCL、SDA)の付いたシンボルを作り、ガイドの接続表をネットリストから作る(線の経路の列は外す)
