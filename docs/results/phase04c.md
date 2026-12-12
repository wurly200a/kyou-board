# Phase 04c 結果: 回路図の設計書への取り込みと、ガイドの接続表の切り替え

- 期間: 2026-12-12 〜
- prompt: `docs/prompts/phase04c.md`(Addendum の有無: なし)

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
