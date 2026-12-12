# KiCad

電気的な接続の正([ADR-0009](../../adr/0009-schematic-source.md))。回路図・基板はここに置く。

- 回路図は phase04b(OLED まで)、phase05(ボタン・LED)で作成・更新する
- M2 の JLCPCB 基板はこの回路図から起こす
- KiCad の版は 10.0.8(CI のイメージ `kicad/kicad:10.0.8` と同じ版の GUI で開く。[ADR-0016](../../adr/0016-kicad-runtime-and-symbols.md))

## ファイル

| ファイル | 中身 |
|---|---|
| `kyou-board.kicad_pro` | プロジェクト(phase04b Step 2)。**無いと `sym-lib-table` が読まれず、ERC が失敗する** |
| `kyou-board.kicad_sch` | 回路図(phase04b Step 2) |
| `sym-lib-table` | プロジェクトのライブラリ表。使うライブラリはすべてここに書く(イメージや手元の KiCad の設定に頼らない) |
| `kyou-board.kicad_sym` | プロジェクトのシンボル(下の「同梱したシンボル」) |

`*.kicad_prl`(手元の表示の設定)、`*-backups/`、`fp-info-cache`、`*.lck`、`_autosave-*` は git で管理しない(`.gitignore`)。

## タスク

- `scripts/run.sh erc`: ERC。違反があれば失敗する。報告は `captures/erc/erc.rpt`
- `scripts/run.sh schematic`: PDF・SVG・ネットリストを `build/hw/` に出す

## 同梱したシンボル

`kyou-board.kicad_sym` の `ESP32-DevKitC` は、Espressif の KiCad ライブラリから、このシンボルだけを取り出し、**ピンの見た目の並びを実物に合わせて変えたもの**。

| 項目 | 値 |
|---|---|
| 出所 | <https://github.com/espressif/kicad-libraries> のタグ `4.0.0`(コミット `c5b4961`)の `symbols/Espressif.kicad_sym` |
| 元ファイルの sha256 | `5b893d7547d68d2e47cd4973de186b308251caf6b55ad3d8c546537c660ba0fa` |
| ライセンス | CC-BY-SA 4.0。設計とそこから作ったファイルには、第 3 条(表示などの条件)を適用しない例外がある(KiCad 公式ライブラリと同じ条件)。元のリポジトリの `LICENSE.md` を参照 |
| 取り出し方 | 元ファイルから `(symbol "ESP32-DevKitC" ...)` の S 式をそのまま取り出し、元ファイルの先頭(`version`・`generator`)を付けた(`scripts/tasks/probe-kicad-layout.sh` と同じ方法) |

| 変えたこと | ピンの位置だけ(`scripts/probe/kicad/devkitc_pinout.py`。wurly200a の依頼、会話、2026-12-12)。USB を下にしたピン配置図の向きで、左の列が上から 1〜19(3V3 … 5V)、右の列が上から 38〜20(GND … CLK)。隠れていた GND のピン(32、38)もそれぞれの位置に出した。本体の枠・文字の位置を合わせ、上端に「ANT」、下端に「USB」の文字を置いた。ピンの番号・名前・種類は変えていない |

変えたシンボルも元と同じ CC-BY-SA 4.0(と例外)に従う。元のライブラリを更新するときは、同じ方法で取り出し直して `devkitc_pinout.py` をかけ、上の表を書き換える。

`power`(`+3V3`、`GND`、`PWR_FLAG`)と `Connector_Generic`(OLED の 4 ピンのコネクタ)は KiCad 公式のライブラリ(イメージと KiCad に同梱)を使う。
