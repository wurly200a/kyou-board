# Phase 04b 結果: KiCad のイメージ、OLED までの回路図、CI の ERC

- 期間: 2026-12-12 〜
- prompt: `docs/prompts/phase04b.md`(Addendum の有無: なし)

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
