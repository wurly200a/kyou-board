# Phase 04c 結果: 回路図の設計書への取り込みと、ガイドの接続表の切り替え

- 期間: 2026-12-12 〜 2026-12-12
- prompt: `docs/prompts/phase04c.md`(Addendum の有無: あり。Step 0 の承認)

## Step 0 の結果

調査日: 2026-12-12。出し直しは `scripts/run.sh probe-schematic-svg`。調査用のソースは `scripts/probe/kicad/svg_crop.py`。出力は `captures/probe-schematic-svg/`(git 管理外)。

### 調査 1: SVG の出し方

| 出し方 | 大きさ | viewBox | 日時を消した 2 回の出力 |
|---|---|---|---|
| 既定(図面の枠あり) | 521KB | A4 全体(297×210mm) | 同じ |
| `--exclude-drawing-sheet` | 437KB | A4 全体 | 同じ |
| `--exclude-drawing-sheet --black-and-white --no-background-color` | 417KB | A4 全体 | 同じ |

- 枠を外しても SVG の大きさは A4 のままで、絵は真ん中の一部だけ。設計書の PDF に幅いっぱいで入れると、回路図は小さく、ピン名が読めない(`captures/probe-schematic-svg/p-2.png`)
- KiCad の SVG は、座標がすべて絶対値の mm(path の `d`、rect、circle)。その最小・最大に余白 5mm を足して `width`・`height`・`viewBox` を書き換えると、**197×105mm に切り詰められた**。
  PDF の幅いっぱいに入り、ピン名まで読める(`captures/probe-schematic-svg/zoom-2.png`)。切り詰めた 2 回の出力もバイト単位で同じ
- 日時は `<title>` の中の 1 か所だけ(phase04 の調査 5)。消せば決定的

### 調査 2: ネットリストから作れる表

- ネットリスト(`kicad-cli sch export netlist`)の各ネットに、部品の参照(`J1`、`U1`)、ピンの番号、ピンの名前、ピンの種類がある。今のネット: `+3V3`、`SCL`、`SDA`、`GND`
- **OLED(J1)のピンの名前は `Pin_1`〜`Pin_4`**(KiCad 公式の `Conn_01x04`)。モジュールの印字(`GND`、`VCC`、`SCL`、`SDA`)は回路図にない(今は注記の文字だけ)
- ブレッドボードの線の経路(例: `g4 → e14`)は物理的な配置なので、ネットリストにない。ガイドでは「1. 線を挿す」の表にすでにある

### 決めること(推奨)

1. **SVG の形**: `--exclude-drawing-sheet --no-background-color`(色はそのまま。線と部品が見分けやすい)で出し、絵のある範囲に切り詰め、日時を消す。
   コミットする場所は `docs/images/schematic/kyou-board.svg`。`04-hardware.md` から `![...](../images/schematic/kyou-board.svg)` で参照する
2. **タスク**: `schematic` が、コミットする SVG とガイドの接続表を書き直し、`build/hw/` にも PDF・SVG・ネットリストを出す。`schematic-check` は描き直して、コミット済みのものと同じかを確かめる(違えば失敗。画面スナップショットの `snapshot` / `snapshot-check` と同じ形)。
   切り詰め・表の生成のスクリプトは `scripts/lib/` に置き、KiCad のイメージの Python で動かす
3. **CI**: `schematic-check` を `hw` ジョブの `erc` の後に足す。領域 `hw` に `docs/images/schematic/` と `docs/guide/assemble.md` を足す(手で書き換えても CI が見つける)。`doc` ジョブはコミット済みの SVG を読むだけ
4. **OLED のピンの名前**: プロジェクトのライブラリに、`Conn_01x04` のピンの名前を `GND`、`VCC`、`SCL`、`SDA` にしたシンボル(例: `OLED_I2C_4pin`)を作り、J1 をそれに替える。
   回路図にモジュールの印字が出て、ネットリストから表が作れる。注記の「J1: OLED モジュールのピン 1 GND …」は要らなくなる
5. **ガイドの接続表**: `docs/guide/assemble.md` の「接続の表」を、ネットリストから作る表(OLED のピン、ネット、ESP32 のピン)に替える。線の経路の列は外す(「1. 線を挿す」の表にある)。
   表は印(`<!-- schematic: begin -->` 〜 `<!-- schematic: end -->`)の間に書き、「回路図から作った表」と書く
6. **wiring.md との整合**: 機械で確かめるのは、回路図とガイドの表の一致(`schematic-check`)。wiring.md(物理的な配置)と回路図の突き合わせは人が見る(phase04b で、wurly200a がピンの並びを確認済み。Step 2 で表を見比べる)
7. **ADR**: 回路図の画像をコミットして CI で確かめることを、新しい ADR に書く([ADR-0015](../adr/0015-committed-screen-snapshots.md) と同じ考え。理由は、`doc` ジョブに KiCad のイメージを持ち込まないため)

### 作業計画

| Step | 内容 | マージ条件 | 依存 |
|---|---|---|---|
| 1 | SVG の切り詰め、`schematic` がコミットする SVG を書く、`schematic-check`(SVG)、`04-hardware.md` に画像、CI の `hw` に `schematic-check` と領域の追加、ADR | 動作変更(PDF に回路図が入る。CI で SVG と回路図の一致を確かめる) | なし |
| 2(承認) | OLED のシンボル(ピンの名前)と J1 の置き換え、ガイドの接続表の生成と `schematic-check` への追加、U-8 を閉じる、`08-build-test-ci.md`、[REQ-112](../requirements/REQ-112.md) の状態。人がガイドの表と wiring.md・実物を見比べる | 動作変更 + 文書 | 1 |

## 要約

回路図の画像(絵のある範囲に切り詰めた SVG)を設計書の PDF に入れ、ガイドの接続表を回路図のネットリストから作るようにした。どちらもコミットし、CI の `schematic-check` が今の回路図と同じかを確かめる。
OLED にピン名の付いたシンボルを作った。wurly200a がガイドの接続表を wiring.md と実物に見比べて確認した。[REQ-112](../requirements/REQ-112.md) の受け入れ基準をすべて満たした。

## PR

| Step | PR | マージ条件 |
|---|---|---|
| prompt | #103 | 文書のみ |
| Step 0 | #104 | 文書のみ |
| Step 1 | #105 | 動作変更(PDF に回路図。CI で画像を確かめる) |
| Step 2(承認) | #106 | 動作変更 + 文書(ガイドの接続表を回路図から作る) |

すべて wurly200a がマージ(2026-12-12)。#106 は #105 の上に積み、#105 のマージ後に main に付け替えた。

## REQ 達成状況

| REQ | 結果状態 | 根拠 |
|---|---|---|
| [REQ-112](../requirements/REQ-112.md) | verified | (1) 回路図と ERC: phase04b(CI のジョブ `hw`)。(2) 設計書への取り込み: `04-hardware.md` の「回路図」の節(図 1)。`schematic-check` が画像を確かめる。main の CI の artifact の PDF に図が入っていることを確認。(3) wiring.md との整合: ガイドの接続表を回路図から作り `schematic-check` で確かめる。wurly200a が表を wiring.md と実物に見比べて確認(会話、2026-12-12) |

## 判断と理由

- 画像はコミットし、CI で回路図と同じかを確かめる([ADR-0017](../adr/0017-committed-schematic-image.md))。`doc` ジョブに KiCad のイメージを持ち込まないため
- SVG は KiCad が A4 全体で出すので、座標の最小・最大で切り詰めた(`scripts/lib/svg_crop.py`)。KiCad の版を上げたら見直す
- OLED のシンボル `OLED_I2C_4pin` を公式の `Conn_01x04` から作り、ピン名を印字の順にした。ネットリストにピン名が入り、ガイドの表を回路図だけから作れる(`scripts/probe/kicad/oled_symbol.py`、`swap_j1.py`)
- ガイドの接続表から線の経路の列を外した(経路は物理的な配置で、回路図にない。「1. 線を挿す」の表に残る)。表は印の間に書き、「手で直さない」と書いた
- wiring.md と回路図の突き合わせは人が見る。機械で確かめるのは回路図とガイドの表の一致まで

## 設計書・文書の更新

- 更新: `docs/architecture/04-hardware.md`(回路図の節、J1、ガイドの表)、`08-build-test-ci.md`(タスク、`hw` の時間)、`09-decisions.md`(ADR-0017)、`docs/hw/kicad/README.md`、`docs/guide/assemble.md`、[REQ-112](../requirements/REQ-112.md)
- 未反映: なし

## 成果物の更新

- 更新: 設計書 PDF(回路図の図 1。Release は `m1`)、組み立て・試し方のガイド(接続表を回路図から作る)、回路図(J1 を OLED のシンボルに)
- 更新しなかったもの: なし

## 新規提案 REQ

- なし

## 証拠

- `captures/probe-schematic-svg/`(SVG の出し方の比較。git 管理外)
- コミットした証拠: `docs/images/schematic/kyou-board.svg`
- GitHub Actions: main の CI の実行 48925041102 の artifact `design-doc` に、回路図の図が入っている
- 出し直しに使うスクリプト: `scripts/tasks/probe-schematic-svg.sh`、`scripts/probe/kicad/`

## 問題・学び

- コミットした SVG は 24,523 行(437KB)ある。#105 の差分は 24,194 行になった。回路図を変えるたびに、この SVG の差分が大きく出る(PR を読むときは、画像のファイルを飛ばして読む)
- `schematic-check` の確かめ方: 画像を 1 バイト変える、回路図の SCL と SDA のラベルを入れ替える、のどちらでも失敗し、戻せば通った

### ハーネスの観点

- PR: 5 本(prompt、Step 0〜2、close。最大の差分 +24,194 行(#105、ほとんどが SVG)、積んだ段数の最大 1)
- マージ待ちで止まった回数: 4 回(prompt、Step 0、Step 1、Step 2)。長かったもの: なし
- 承認ゲート以外で人の介入が必要だった場面: ガイドの接続表と wiring.md・実物の見比べ
- 手順書どおりにいかなかった箇所: なし
- ハーネスに反映したこと: なし
- 反映しなかった改善候補: なし

## 次フェーズへの申し送り

- phase05(ボタン・LED): 回路図に部品を足したら `scripts/run.sh schematic` を実行して、画像とガイドの接続表をコミットする。ガイドの接続表は今は OLED(J1)の行だけを作るので、ボタン・LED の行を作るように `scripts/lib/wiring_table.py` を広げる
