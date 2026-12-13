---
id: ADR-0025
title: 画面の日本語は PixelMplus 12 から使う字だけを 1bit のフォントにし、生成物をコミットする
status: accepted
date: 2026-12-13
reqs: [REQ-001]
supersedes:
---

## 背景

画面(128×64、1bit)に、今日・明日の収集品目を漢字で出す([REQ-001](../requirements/REQ-001.md)。品目は漢字 + アイコン、phase08 の Addendum)。
LVGL に組み込みの CJK のフォントは、「燃」「剪」「枝」がなく、4bpp(なめらかに見せる多階調)で 1bit の画面に向かない(`docs/results/phase08.md` の調査 1)。

## 選択肢

1. ドットのフォント(PixelMplus 12 px)から使う字だけを `lv_font_conv` で 1bit の C にし、生成物をコミットする — 1bit でもはっきり読める。小さい(111 字で約 4 KB)/ 字を足すたびに作り直す
2. 同じフォントの 10 px・美咲ゴシック 8 px — 小さい / 漢字が潰れて読めない
3. Noto Sans CJK など、なめらかな字形のフォント — 字が多い / 1bit では崩れやすい。TTC は `lv_font_conv` が読めなかった
4. ビルドのたびにフォントを作る — 字の足し忘れがない / ビルドに node と道具とネットワークが要る

## 決定

1(wurly200a の同意、会話、2026-12-13。phase08 Step 0 の決めること 5)。

- 生成物 `src/ui/fonts/kyou_font_12.c`(12 px、1bit)と字の一覧 `kyou_font_12.chars` をコミットする。ビルドに道具は要らない。
- 作り直すのは `scripts/run.sh font`: PixelMplus の zip(版と SHA-256 を固定)から、`node:22-alpine` のコンテナで `lv_font_conv` 1.5.3 を動かす。
- 入れる字: ASCII の印字できる字、`src/ui/fonts/base.chars`、画面とロジックのソースの文字列のリテラルの中の字、ルールのデータの `short=` の値(`scripts/lib/font_chars.py`)。
- 単体テスト `Req001_Font.*` が、一覧の字と ASCII がフォントにあることを確かめる。画面に出す文字列の字がフォントにあるかのテストは、画面を作る Step(phase08a Step 4)で足す。

## 理由と影響

- 字を足し忘れると、画面でその字が出ない。上のテストで見つけ、`font` の実行を促す。
- PixelMplus は M+ FONT LICENSE(使用・複製・改変・再配布が自由で、表示の義務はない)。出所とライセンスは `src/ui/fonts/README.md`。Release でファームウェアを配るときの表示は U-18 で決める。
- 依存(`node:22-alpine`、`lv_font_conv`、PixelMplus の zip)は、作り直すときだけ使う。CI は使わない。
