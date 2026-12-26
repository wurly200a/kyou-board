# KiCad

電気的な接続の正([ADR-0009](../../adr/0009-schematic-source.md))。回路図はここに置く。

- 回路図は phase04b(OLED まで)、phase05(ボタン・LED)で作成・更新する
- 専用の基板は、このリポジトリでは作らない(ブレッドボード版が完成形。`docs/roadmap.md` の M3)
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
- `scripts/run.sh schematic`: PDF・SVG・ネットリストを `build/hw/` に出し、設計書の画像(`docs/images/schematic/kyou-board.svg`)とガイドの接続表(`docs/guide/assemble.md` の印の間)を書き直す。**回路図を変えたら実行してコミットする**
- `scripts/run.sh schematic-check`: コミット済みの画像と接続表が、今の回路図と同じか(CI のジョブ `hw`)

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

`kyou-board.kicad_sym` の `OLED_I2C_4pin`(J1)は、KiCad 公式の `Connector_Generic:Conn_01x04`(KiCad 10.0.8 に同梱。ライセンスは KiCad 公式ライブラリの条件 = CC-BY-SA 4.0 と、設計への例外)から作った。
変えたのは、名前、ピンの名前(`Pin_1`〜`4` → `GND`・`VCC`・`SCL`・`SDA`。写真のモジュールの印字の順)、ピンの名前の表示、本体の枠の幅、Value・Description だけ
(`scripts/probe/kicad/oled_symbol.py`。phase04c)。ピンの名前はネットリストに入り、ガイドの接続表に使う。

`power`(`+3V3`、`GND`、`PWR_FLAG`)、`Switch:SW_Push`(SW1・SW2)、`Device:LED`(D1)、`Device:R`(R1)は KiCad 公式のライブラリ(イメージと KiCad に同梱)を使う。SW1・D1・R1 は phase05b で足した(`scripts/probe/kicad/add_button_led.py`。ピンは ADR-0018)。SW2 の追加と LED の GPIO32 への移動も phase05b(`scripts/probe/kicad/add_button2.py`。ADR-0020)。`Connector_Generic` は今は使っていないが、ライブラリ表に残している。
