# Phase 04b: KiCad のイメージ、OLED までの回路図、CI の ERC

- 作成日: 2026-12-12
- 対象 REQ: [REQ-112](../requirements/REQ-112.md)(受け入れ基準の 1 つ目「回路図が docs/hw/kicad/ にあり、CI で ERC が通る」)
- 設計書更新範囲: `docs/architecture/04-hardware.md`(正とする情報に回路図のファイルを書く。画像の取り込みは 04c)、`docs/architecture/08-build-test-ci.md`(KiCad のタスク・イメージ・CI の領域 `hw`)、
  `docs/hw/kicad/README.md`、ADR(KiCad のイメージ、DevKitC のシンボルの同梱。[ADR-0009](../adr/0009-schematic-source.md) は書き換えない)
- 成果物の更新: 回路図(`docs/hw/kicad/`。`docs/deliverables.md` の「回路図」の行。Step 2 で作る)
- 親フェーズ: `docs/prompts/phase04.md`(Step 0 の結果: `docs/results/phase04.md`)

## 目的

ESP32-DevKitC と OLED の電気的な接続を KiCad の回路図にし、CI で ERC を通す。以後、回路図が電気的な接続の正になる([ADR-0009](../adr/0009-schematic-source.md))。

## 前提・既知の事実

親の Step 0 で決まったこと(`docs/prompts/phase04.md` の Addendum 2026-12-06。wurly200a の回答、#91 のコメント。wurly200a が #91 をマージ、2026-12-06)。再調査しない:

- **イメージ**(決定 8、U-3): `kicad/kicad:10.0.8` をタグで固定し、派生イメージを作らずにそのまま使う(`-full` は使わない)。圧縮 812MB、展開後 2.5GB。
  中に `kicad-cli` 10.0.8、Python 3.13.5、公式のシンボル(`Connector_Generic`、`power` を含む)。ユーザーは `kicad`(uid 1000、`HOME=/home/kicad` にライブラリ表の設定)
- **ERC**: `kicad-cli sch erc --exit-code-violations` は、違反があると終了コード 5、無ければ 0。`--format json` もある。
  プロジェクトのライブラリ表(`sym-lib-table`)と `.kicad_pro` が無いと、`lib_symbol_issues` の警告がシンボルごとに出て失敗する
- **出力**: `kicad-cli sch export svg / pdf / netlist` が使える。SVG は `<title>` の日時以外は決定的(SVG のコミットと設計書への取り込みは 04c)
- **ライブラリ**(決定 7): Espressif の `espressif/kicad-libraries` 4.0.0 の `symbols/Espressif.kicad_sym` から `ESP32-DevKitC` のシンボル(38 ピン)だけを取り出し、
  プロジェクトのライブラリ `docs/hw/kicad/kyou-board.kicad_sym` に同梱する。出所(リポジトリ・版・ファイル)とライセンス(CC-BY-SA 4.0 と、設計への例外)を `docs/hw/kicad/README.md` に書く。
  CI はネットワークからライブラリを取らない。シンボルのピンの並びは `docs/hw/wiring.md` の実物の並びと一致する(親の調査 3)
- OLED は KiCad 公式の `Connector_Generic:Conn_01x04`(値に「OLED 0.96in I2C (SSD1315)」)、電源は `power:+3V3`・`power:GND`・`power:PWR_FLAG`。フットプリントは基板化(M2)まで使わない
- **回路図の作り方**(決定 6、案 C): 最初の版はエージェントがテキストで書く(線と配置も整え、人が読める図にする)。以後は `.kicad_sch` を正とし、人が GUI で見た目を整えてよい(任意)。
  接続の正しさは ERC で確かめる。調査用の生成スクリプト `scripts/probe/kicad/gen_sch.py` は ERC が通り、ネットリストも配線と一致したが、図は読みにくい(ラベルと電源シンボルがピンに重なる)
- **CI**(決定 9): 新しい領域 `hw`(`docs/hw/kicad/`)とジョブ `hw`。ステップは `erc`(`schematic-check` は 04c)
- **人の確認**(決定 12): 回路図と実物(wiring.md・写真)を突き合わせる。GUI で見た目を整える(任意)
- 開発機の KiCad(GUI)は 10.0.8(apt の `kicad 10.0.8~ubuntu24.04.1`)。イメージと同じ版
- 接続(`docs/hw/wiring.md`、人が確認済み): OLED の GND → GND、VCC → 3V3、SCL → GPIO22、SDA → GPIO23。ESP32 の 3V3・GND は電源レールへ。
  ESP32 の上側のピンは c 段(phase04a で訂正)。モジュール上の I2C のプルアップ抵抗の有無は不明(ESP32 の内部プルアップを有効にして動いている)
- 未確認(親の調査 2): GitHub Actions でのイメージの取得時間。CI のランナーの uid(1001)で、`HOME=/home/kicad`(uid 1000 の持ち物)の設定を読めるか・書けなくて困らないか

## Step 0: 残りの確認(ここまでやって止まる)

- 確かめること
  - uid 1001 で `kicad-cli sch erc` と `export` が動くか(手元で `-u 1001:1001` を付けて試す)。動かなければ回避の方法
  - プロジェクトのファイル構成(`kyou-board.kicad_pro`、`kyou-board.kicad_sch`、`sym-lib-table`、`kyou-board.kicad_sym`)と、git で管理しないもの(`*.kicad_prl`、`*-backups/`、`fp-info-cache` など)
  - DevKitC のシンボルの取り出し方(取り出したファイルをそのままコミットするか、取り出すスクリプトも置くか)
  - 回路図の描き方: 線で結ぶか、ラベル(ネット名)で結ぶか。電源シンボルの置き方。図面の大きさ(A4 か A5)
  - ERC の設定(`.kicad_pro` の違反の重大度)を既定のままでよいか
  - タスク名(`erc`、`schematic` など)と出力先、CI の `hw` ジョブの形(`.github/ci-areas`、`ci.yml`、`scripts/tasks/ci.sh` の並び)
- 結果は `docs/results/phase04b.md` の「Step 0 の結果」に書き、作業計画(Step ごとにマージ条件と依存する Step)を確定する
- PR を出して承認を待つ(マージが承認)

<!-- 以下は見込み。Step 0 の作業計画で確定する -->

## Step 1: KiCad のイメージ、タスク、DevKitC のシンボル

- やること: ERC・出力の run.sh タスク、DevKitC のシンボルの同梱、`docs/hw/kicad/README.md`、ADR(イメージ、シンボル)
- マージ条件: 追加のみ(新しいタスク。`ci` からは呼ばない)
- 完了確認: 調査用の回路図で、`erc` タスクが違反なしで通り、違反のある回路図では失敗する

## Step 2: OLED までの回路図と CI の ERC(承認)

- やること: `docs/hw/kicad/kyou-board.kicad_sch`。CI の領域 `hw` とジョブ、`ci` の並び。`04-hardware.md`・`08-build-test-ci.md`。GitHub Actions での取得時間を測る。
  人が回路図と実物を突き合わせ、必要なら GUI で見た目を整える
- マージ条件: 動作変更(CI に ERC が入る)
- 完了確認: `scripts/run.sh ci` と GitHub Actions で ERC が通る。人の突き合わせの結果

## 完了条件

- 対象 REQ の受け入れ基準: 回路図が `docs/hw/kicad/` にあり、CI で ERC が通る([REQ-112](../requirements/REQ-112.md) の 1 つ目)
- 回路図と実物(wiring.md)の接続が一致することを人が確かめた
- `scripts/run.sh ci` が手元で通り、GitHub Actions も通る

## 範囲外

- 回路図の画像の設計書への取り込み、SVG のコミットと `schematic-check`(04c)
- ネットリストからガイドの接続表を生成すること(04c)
- ボタン・LED(phase05、[REQ-107](../requirements/REQ-107.md))
- フットプリントの割り当てと基板(M2)

<!-- 承認(確定)後は本文を書き換えない。範囲の変更・Step 0 の承認内容は Addendum として末尾に追記する。
     形: ## Addendum YYYY-MM-DD: <見出し> の下に箇条書き。回答・承認は「(<ユーザー名> の回答、#<PR> のコメント、YYYY-MM-DD)」のように、
     @ を付けないユーザー名と根拠を書く(docs/workflow.md §2「人の書き方」) -->

## Addendum 2026-12-12: Step 0 の承認

- wurly200a が #99 をマージ(2026-12-12)。`docs/results/phase04b.md`「Step 0 の結果」の推奨 1〜7 と作業計画(Step 2 つ)のとおりに進める
  - 手元の uid で動かし、`HOME` はコンテナの中(`in_kicad`)。プロジェクトのライブラリ表に 3 つのライブラリを書く
  - DevKitC のシンボルは取り出したファイルをコミット(出所・ライセンス・元ファイルの sha256 を README に)
  - 最初の回路図は生成スクリプトで作って見た目を直し、以後は `.kicad_sch` が正
  - タスク `erc`・`schematic`、CI の領域とジョブ `hw`
