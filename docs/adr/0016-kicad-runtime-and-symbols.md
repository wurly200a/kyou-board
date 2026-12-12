---
id: ADR-0016
title: KiCad は公式イメージを手元の uid で動かし、ライブラリはプロジェクトに閉じる
status: accepted
date: 2026-12-12
reqs: [REQ-112]
supersedes:
---

## 背景

回路図の ERC と出力(PDF・SVG・ネットリスト)を、手元と CI で同じように動かす必要があった([ADR-0009](0009-schematic-source.md)、U-3)。
ESP32-DevKitC のシンボルは KiCad の公式ライブラリになく、Espressif のライブラリにある。
調査: `docs/results/phase04.md`(調査 2〜4)、`docs/results/phase04b.md`(調査 1〜2)。

## 選択肢

イメージ:
1. 公式の `kicad/kicad`(Docker Hub)をタグで固定してそのまま使う — 手元の作業がない / 圧縮 812MB
2. 派生イメージを作る — 設定を焼き込める / 作る・公開する手間

動かし方:
1. イメージのユーザー(uid 1000)のまま — 手元の uid と違うと、出したファイルの持ち主がずれる
2. 手元の uid で、`HOME` をコンテナの中の書ける場所にする — CI(uid 1001)でも手元でも同じ。イメージのユーザーの設定(公式ライブラリの表)は使えない

DevKitC のシンボル:
1. Espressif のライブラリのファイル全体(959KB)を同梱
2. CI で毎回取得
3. `ESP32-DevKitC` のシンボルだけを取り出して同梱(11.6KB)

## 決定

- イメージは 1(`kicad/kicad:10.0.8`。`-full` は使わない)。`scripts/lib/kicad.sh` の `KICAD_IMAGE`
- 動かし方は 2(`in_kicad`)。そのため、使うライブラリはすべてプロジェクトの `sym-lib-table`(`docs/hw/kicad/`)に書く。公式の `power` と `Connector_Generic` は `${KICAD10_SYMBOL_DIR}` で指す
- シンボルは 3。出所(タグとコミット)、元ファイルの sha256、ライセンス(CC-BY-SA 4.0 と、設計への例外)を `docs/hw/kicad/README.md` に書く

## 理由と影響

- uid 1001 で `HOME` が `/` のままだと、KiCad が設定のフォルダーを作れずにエラーを出す。また、公式ライブラリが見つからず `lib_symbol_issues` で ERC が失敗する(phase04b 調査 1)
- プロジェクトに閉じたので、ネットワークにも、イメージや手元の KiCad の設定にも依存しない。開発機の KiCad(GUI)も 10.0.8 で、同じファイルを開ける
- `.kicad_pro` が無いとプロジェクトの `sym-lib-table` が読まれない(phase04b Step 1 で確認)。回路図には必ず置く
- KiCad の版を上げるときは、`KICAD_IMAGE`、`sym-lib-table` の `KICAD10_SYMBOL_DIR`(版の番号を含む)、開発機の KiCad を一緒に変える
