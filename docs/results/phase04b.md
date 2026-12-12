# Phase 04b 結果: KiCad のイメージ、OLED までの回路図、CI の ERC

- 期間: 2026-12-12 〜 2026-12-12
- prompt: `docs/prompts/phase04b.md`(Addendum の有無: あり。Step 0 の承認)

## Step 0 の結果

調査日: 2026-12-12。出し直しは `scripts/run.sh probe-kicad` → `scripts/run.sh probe-kicad-layout`。
調査用のソースは `scripts/probe/kicad/gen_sch_tidy.py`。出力は `captures/probe-kicad-layout/`(git 管理外)。

### 調査 1: CI のランナーの uid(1001)で動くか

| uid | `HOME` | ERC の結果 |
|---|---|---|
| 1000(イメージのユーザーと同じ) | イメージのまま(`/home/kicad`) | 違反 0 件、終了コード 0 |
| 1001 | イメージのまま(`/` になる) | 違反 0 件、終了コード 0。ただし `Directory '/.config' couldn't be created` などのエラーが出る |
| 1001(gid 1001 / 127) | `/tmp/h`(書ける場所) | 違反 0 件、終了コード 0。エラーなし |

- **条件**: プロジェクトのライブラリ表(`sym-lib-table`)に、使うライブラリを 3 つとも書く(`kyou-board`、`power`、`Connector_Generic`。公式の 2 つは `${KICAD10_SYMBOL_DIR}` で指す)。
  親の調査(phase04 の調査 4)では Espressif のライブラリだけを書き、公式の 2 つはイメージのユーザーの設定(`/home/kicad/.config`)に頼っていた。
  そのため、`HOME` が変わると公式の 2 つが見つからず、`lib_symbol_issues` で失敗していた
- → **手元の uid で動かし、`HOME` はコンテナの中の書ける場所にする**(`in_builder` と同じ形)。こうすると、手元と CI で同じ動きになる
- 調査の途中で、uid 1001 のまま出力をして、手元のマシンの別のユーザー(uid 1001)の持ち物のファイルを `captures/` に作ってしまった。消して、出力は手元の uid にした。
  タスクでは、手元の uid で動かす形にする

### 調査 2: DevKitC のシンボルだけのライブラリ

- Espressif のライブラリ 4.0.0(`symbols/Espressif.kicad_sym`、959KB)から、`ESP32-DevKitC` のシンボルの S 式だけを取り出し、ライブラリのヘッダーを付けて `kyou-board.kicad_sym`(11.6KB)にした
- このライブラリを `kyou-board` の名前でライブラリ表に書き、`kyou-board:ESP32-DevKitC` として使うと、**ERC は違反 0 件**(`lib_symbol_issues` も出ない)

### 調査 3: 回路図の描き方

- 生成スクリプト `gen_sch_tidy.py` を書いた。使うピンからは短い線(5.08mm)を外に引き、線の先にネットのラベル(SCL、SDA)と電源シンボル(+3V3、GND)を置く。使わないピンには no_connect を置く
- **最初の版で、ERC が短絡を見つけた**: OLED のコネクタの GND(1 番)と +3V3(2 番)で、線の先を縦に曲げて電源シンボルを置いたところ、隣のピンの線の端に重なった。
  ERC は `pin_to_pin` と `multiple_net_names`、ネットリストは `+3V3` に GND のピンが入っていた。電源シンボルを曲げずに外向きに回して置いたら、違反 0 件になった
- 最後の版のネットリスト: `+3V3 = J1.2, U1.1` / `SCL = J1.3, U1.36` / `SDA = J1.4, U1.37` / `GND = J1.1, U1.14, U1.32, U1.38`。**wiring.md と一致**
- 見た目(`captures/probe-kicad-layout/zoom-1.png`): ESP32 の横のピンからの線とラベルは読める。まだ直す所が 2 つある
  - 上下に出るピン(3V3、GND)の電源シンボルの向きが横向き
  - OLED 側の `+3V3` と `GND` の名前が重なっている
  - 部品の値(`ESP32-DevKitC-VE`)と下の電源シンボルが重なっている。Step 2 で直す

### 調査 4: KiCad が作るファイル

- `kicad-cli` は ERC だけでも `<プロジェクト>.kicad_prl`(手元の表示の設定)を書く。GUI は、さらにバックアップ(`<プロジェクト>-backups/`)、`fp-info-cache`、ロックのファイル(`*.lck`)、自動保存(`_autosave-*`)を作る(KiCad の作法。GUI で作るものは**推定**で、Step 2 で GUI で開いて確かめる)

### 決めること(推奨)

1. **動かし方**: 手元の uid で動かし、`HOME` はコンテナの中の書ける場所にする。`scripts/lib/kicad.sh` に `in_kicad`(`in_builder` と同じ形)を置く。イメージは `kicad/kicad:10.0.8`(タグで固定)
2. **ファイル構成**(`docs/hw/kicad/`): `kyou-board.kicad_pro`、`kyou-board.kicad_sch`、`sym-lib-table`(3 つのライブラリ)、`kyou-board.kicad_sym`(DevKitC のシンボル)、`README.md`。
   `.gitignore` に `*.kicad_prl`、`*-backups/`、`fp-info-cache`、`*.lck`、`_autosave-*` を足す
3. **シンボルの取り出し**: 取り出したファイルをコミットする。取り出しのスクリプトは置かない。`README.md` に出所、ライセンス、元ファイルの sha256 を書く。
   Espressif のライブラリを更新するときは、調査用のタスク(`probe-kicad-layout`)の取り出し方でやり直す
4. **描き方**: 調査 3 の形にする(線の先にラベルと電源シンボル、電源シンボルは外向き、使わないピンは no_connect、A4)。最初の版は生成スクリプトで作り、見た目を直してから `.kicad_sch` をコミットする。
   以後は `.kicad_sch` が正で、生成スクリプトは使わない。人が GUI で整えてよい(任意)
5. **ERC の設定**: 既定の重大度のまま。除外はしない
6. **タスク**:
   - `erc`: ERC を実行し、違反があれば失敗する。報告は `captures/erc/`
   - `schematic`: PDF・SVG・ネットリストを `build/hw/` に出す。SVG のコミットは 04c
7. **CI**: `.github/ci-areas` に領域 `hw`(`docs/hw/kicad/`)を足し、ジョブ `hw` を足す(イメージの取得、`erc`)。`scripts/tasks/ci.sh` の最後に `erc` を足す。
   `checkpoint` の `needs` と `RESULTS` にも足す。GitHub Actions での取得の時間は Step 2 で測る

### 作業計画

| Step | 内容 | マージ条件 | 依存 |
|---|---|---|---|
| 1 | `in_kicad`、`erc`・`schematic` のタスク、DevKitC のシンボル(`kyou-board.kicad_sym`)と `sym-lib-table`、`docs/hw/kicad/README.md`、`.gitignore`、ADR(KiCad の実行環境とシンボルの同梱) | 追加のみ(新しいタスク。`ci` からは呼ばない。回路図がまだ無いので、タスクは調査用の回路図で確かめる) | なし |
| 2(承認) | 回路図 `kyou-board.kicad_sch` と `.kicad_pro`、CI の領域 `hw` とジョブ、`04-hardware.md`・`08-build-test-ci.md`、[REQ-112](../requirements/REQ-112.md) の受け入れ基準の 1 つ目。人が実物と突き合わせ、GUI で開いて確かめる | 動作変更(CI に ERC が入る) | 1 |

## 要約

ESP32-DevKitC と OLED の接続を KiCad の回路図(`docs/hw/kicad/kyou-board.kicad_sch`)にし、CI のジョブ `hw` で ERC を通すようにした。
DevKitC のシンボルは Espressif のライブラリから取り出し、ピンの見た目の並びを実物のピン配置図に合わせた。wurly200a が KiCad の GUI で開き、ピンの並びが実物と合っていることを確かめた。

## PR

| Step | PR | マージ条件 |
|---|---|---|
| prompt | #98 | 文書のみ |
| Step 0 | #99 | 文書のみ |
| Step 1 | #100 | 追加のみ |
| Step 2(承認) | #101 | 動作変更(CI に ERC) |

すべて wurly200a がマージ(2026-12-12)。#101 は #100 の上に積み、#100 のマージ後に main に付け替えた。

## REQ 達成状況

| REQ | 結果状態 | 根拠 |
|---|---|---|
| [REQ-112](../requirements/REQ-112.md) | 持ち越し(planned、phase を 04c に)。受け入れ基準の 1 つ目を満たした | 回路図が `docs/hw/kicad/` にあり、CI のジョブ `hw` で ERC が違反 0 件(#101 の CI の実行 48912947211、`logs/erc.log`)。2・3 つ目(設計書への取り込み、wiring.md との整合)は 04c |

## 判断と理由

- KiCad は公式イメージ `kicad/kicad:10.0.8` を手元の uid で動かし、ライブラリはプロジェクトの `sym-lib-table` に閉じた([ADR-0016](../adr/0016-kicad-runtime-and-symbols.md))
- DevKitC のシンボルのピンを、USB を下にしたピン配置図の向きに並べ替えた。ピン名は機能名のまま(wurly200a の依頼と回答、会話、2026-12-12)。
  隠れていた GND のピン 32・38 も出し、3 本とも GND につないだ。ピンの番号・名前・種類は変えていない(`scripts/probe/kicad/devkitc_pinout.py`、`docs/hw/kicad/README.md`)
- 最初の回路図は生成スクリプト(`scripts/probe/kicad/gen_first_schematic.py`。記録として残す)で作り、`kicad-cli sch upgrade` で KiCad 10 の形式にした。以後は `.kicad_sch` が正
- `.kicad_pro` は、wurly200a が GUI で開いたときに KiCad が書いたもの(既定の設定だけで、パスなどは入っていない)をコミットした。これでも ERC は通る

## 設計書・文書の更新

- 更新: `docs/architecture/04-hardware.md`(回路図のファイル、J1 のピン)、`08-build-test-ci.md`(タスク `erc`・`schematic`、ジョブ `hw`)、`09-decisions.md`(ADR-0016)、`docs/hw/kicad/README.md`、[REQ-112](../requirements/REQ-112.md)
- 未反映: なし(回路図の画像の取り込みは 04c の範囲)

## 成果物の更新

- 更新: 回路図(`docs/hw/kicad/`。成果物定義の「回路図」の行。確かめ方は CI の ERC)
- 更新しなかったもの: 組み立て・試し方のガイド(配線は変わっていない。接続表の切り替えは 04c)

## 新規提案 REQ

- なし

## 証拠

- `captures/erc/erc.rpt`(手元の ERC の報告。git 管理外)
- GitHub Actions: #101 の CI の実行 48912947211(ジョブ `hw` は成功。イメージの取得 19 秒、`erc` 9 秒、ジョブ全体 32 秒。`program` と並んで走るので、CI 全体の時間は延びない)
- 出し直しに使うスクリプト: `scripts/tasks/probe-kicad-layout.sh`、`scripts/probe/kicad/`

## 問題・学び

- 最初の生成で、OLED のコネクタの GND と +3V3 の線が重なって短絡していた。ERC が見つけた(Step 0 の調査 3)
- Step 0 の調査で、CI の uid(1001)のまま出力したファイルが、手元のマシンの別のユーザーの持ち物になった。消して、調査用のタスクは手元の uid で出力するよう直した。タスク(`in_kicad`)は手元の uid で動く
- #101 の最初の CI が失敗した: `ci.yml` の `areas` ジョブの `outputs:` に `hw` を足し忘れ、ジョブ `hw` が飛ばされた。`checkpoint` が「走るはずのジョブが飛ばされた」として落としたので、検査の抜けは main に入らなかった。
  `scripts/run.sh check` はこの抜けを見つけない(`.github/ci-areas` の領域が `areas` ジョブの `outputs:` にあるかは検査していない)→ roadmap の U-17
- 回路図のファイルは大きい(約 2,400 行)。#101 は差分が 3,276 行になった(ほとんどが KiCad のデータ)

### ハーネスの観点

- PR: 5 本(prompt、Step 0〜2、close。最大の差分 +3,276 行(#101、ほとんどが回路図のデータ)、積んだ段数の最大 1)
- マージ待ちで止まった回数: 4 回(prompt、Step 0、Step 1、Step 2)。長かったもの: なし
- 承認ゲート以外で人の介入が必要だった場面: シンボルのピンの並びを実物に合わせる依頼と、向き・ピン名の選択、GUI での確認
- 手順書どおりにいかなかった箇所: なし(積んだ PR の付け替えは open-pr の手順 8 のとおり)
- ハーネスに反映したこと: なし
- 反映しなかった改善候補: U-17(`check` で、`.github/ci-areas` の領域が `areas` ジョブの `outputs:` にあるかを検査する)

## 次フェーズへの申し送り

- 04c: 回路図の SVG のコミットと `schematic-check`(日時を消して決定的にする)、`04-hardware.md` への取り込み、ネットリストからガイドの接続表を生成、U-8 を閉じる、[REQ-112](../requirements/REQ-112.md) の残りの受け入れ基準
- `schematic` タスクは `build/hw/` に PDF・SVG・ネットリストを出す。SVG は図面の枠(A4)ごと出る
