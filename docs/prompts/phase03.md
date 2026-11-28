# Phase 03: 表示(LVGL を 3 ターゲットで)、画面スナップショット、回路図と ERC

- 作成日: 2026-11-29
- 対象 REQ: [REQ-101](../requirements/REQ-101.md)(SDL ウィンドウの受け入れ基準だけ), [REQ-111](../requirements/REQ-111.md), [REQ-112](../requirements/REQ-112.md)
- 設計書更新範囲: `docs/architecture/05-display-input.md`(表示の HAL と各ターゲットのバックエンド、画面スナップショットの章)、`docs/architecture/04-hardware.md`(回路図の置き場と ERC)、`docs/architecture/03-software.md`(ディレクトリ構成)、`docs/architecture/08-build-test-ci.md`(タスク、コンテナ、成果物)、`docs/architecture/book.yaml`(生成の章の追加)、`docs/hw/kicad/README.md`、`docs/hw/wiring.md`(回路図との突き合わせの記録だけ)、ADR(依存とイメージの決定。ADR-0003・ADR-0009 は書き換えず、新しい ADR で補う)
- 親フェーズ: なし

## 目的

LVGL v9 の同じ UI コードで、ホスト(SDL ウィンドウ)・QEMU(仮想パネル)・実機(SSD1315 OLED)に画面を出す。
ホスト実行から画面のスナップショット(PNG)を自動で取り、設計書の PDF に取り込む。
OLED までの接続を KiCad の回路図にし、CI で ERC を通して、回路図の PDF/SVG を設計書に取り込む。

## 前提・既知の事実

- [ADR-0003](../adr/0003-ui-lvgl.md)(accepted): UI は LVGL v9。論理解像度 128×64 の白黒で描き、表示バックエンドで変換する
  (実機: SSD1315 へ 1bit ページ転送 / QEMU: `esp_lcd_qemu_rgb` の RGB565 に拡大変換 / ホスト: SDL)。QEMU の仮想パネルは ARGB8888 と RGB565 のみ
- [ADR-0002](../adr/0002-targets-hal.md): 表示は HAL インターフェースにし、ターゲットごとに実装を差し替える。アプリ層・サービス層はハードウェアに依存させない
- [ADR-0009](../adr/0009-schematic-source.md): KiCad の回路図(`docs/hw/kicad/`)が電気的な接続の正。`docs/hw/wiring.md` はブレッドボード上の配置の記録。ERC と PDF/SVG 出力は CI で行う
- 構成(phase01a): 共通コア `core/`(ライブラリ `kyou_core`)、ホスト `host/`(実行ファイル `kyou-host` と GoogleTest の `host_tests`)、ファームウェア `firmware/`(ESP-IDF)。
  ビルド・QEMU・ホストの実行はすべてビルダーコンテナ内(`in_builder`、`scripts/lib/builder.sh`。既定のイメージは ESP-IDF v5.5.5 + QEMU 9.2.2 + GoogleTest、[ADR-0010](../adr/0010-builder-image-qemu.md))
- 既存のタスク: `build`、`build-host`、`run-host`、`test`、`sim`(常駐)、`sim-test`(QEMU で起動してログの行を検出)、`flash`、`monitor`(常駐)、`doc`、`trace`、`check`、`ci`
- 設計書の PDF(phase02、[ADR-0012](../adr/0012-doc-pdf-typst.md)): `book.yaml` の順に pandoc + Typst で結合。`generated: true` の章は生成スクリプトが `build/doc/` に出力したものを差し込む。
  文書用イメージは `pandoc/typst` + Noto CJK を実行時に `docker build`(`docker/doc/`)。CI の実行ごとに PDF が artifact に残る
- 図(mermaid)は phase02 では扱っていない([REQ-108](../requirements/REQ-108.md) の未確定事項)。画像(PNG・SVG)を PDF に入れるのはこのフェーズが初めて
- ハードウェア(`docs/hw/wiring.md`、人が確認済み): ESP32-DevKitC-VE(ESP32-WROVER-E)、0.96" 128×64 OLED(I2C、SSD1315)。
  OLED の SCL = **GPIO22**、SDA = **GPIO23**、VCC = 3V3、GND。ボード上の LED は電源表示のみ
- 不明(wiring.md): OLED の I2C アドレス(0x3C が一般的だが**推定**)、モジュール上のプルアップ抵抗の有無、SSD1306 互換ドライバで動くか、電源レールの区画の切れ目
- 実機の書き込み・確認は `flash` → `monitor`(`docs/results/phase01.md`「実機確認の手順と結果」)
- 日本語フォント・画面レイアウトは phase07([REQ-001](../requirements/REQ-001.md) の未確定事項)。このフェーズの画面は確認用の仮の画面でよい
- このフェーズに移した課題(roadmap の「フェーズ未割当の課題」):
  - U-3: KiCad 用のコンテナイメージ
  - U-8: CI の doc を別ジョブにして build と並列にするか(#21 の計測では doc 11 秒 / 全体 約 3.5 分で見送り)。回路図・画面スナップショットが文書に入った時点で測り直す
- ハーネスの変更は `harness-change/<slug>` で行う(harness ブランチがあるので harness への PR。workflow.md §7)。プロジェクト固有のタスク(表示・回路図の run.sh タスク、CI のステップ)は phase02 と同じく phase の作業として main に入れる

## Step 0: 調査・計画(ここまでやって止まる)

- 調べること
  - LVGL v9 の入れ方(版、ホストと ESP-IDF の両方で同じソースを使う方法: ESP-IDF の component manager / git submodule / CMake の FetchContent)。ライセンス
  - ホストの SDL:
    - ビルダーイメージに SDL2 の開発パッケージがあるか(無ければ派生イメージに足すか、別の方法か)
    - コンテナ内の実行から、開発機のウィンドウに出せるか(X11 / Wayland の受け渡し)。CI ではウィンドウなし(SDL の dummy ドライバ、またはバッファから直接 PNG)
  - 画面スナップショット: LVGL の描画バッファ(または `lv_snapshot`)から PNG に書く方法。拡大率、白黒の色、決定的に同じ画像になるか(時刻・アニメーションの影響)
  - QEMU: ビルダーの QEMU 9.2.2 で `esp_lcd_qemu_rgb` の仮想パネルが使えるか。CI(画面なし)での確かめ方(ログの行、QEMU monitor の `screendump` など)
  - 実機: SSD1315 を ESP-IDF の `esp_lcd` の SSD1306 ドライバで動かせるか。I2C アドレスとプルアップ(人の確認が要るもの、ロジックアナライザなしで確かめる方法)
  - KiCad(U-3): `kicad-cli` を含むコンテナイメージの候補(公式 `kicad/kicad` など)のサイズと取得時間を測る。ERC と PDF/SVG の出力を実際に試す
  - ESP32-DevKitC のシンボル・フットプリントの入手方法([REQ-112](../requirements/REQ-112.md) の未確定事項)とライセンス
  - 画像・SVG を Typst の PDF に入れる方法(`book.yaml` の生成の章として足す)
  - doc の時間を測り直す(U-8。スナップショットと回路図の生成を含めた見込み)
- 決めること(選択肢と推奨を提示)
  - LVGL の版と入れ方、SDL の入れ方(依存の追加。新しい ADR)
  - 表示の HAL インターフェースの形(どこまでを HAL にし、LVGL の display driver とどうつなぐか)
  - スナップショットのタスク名・出力先・どの画面を撮るか
  - KiCad のイメージ(U-3。新しい ADR)と、DevKitC のシンボルの持ち方
  - 回路図・スナップショットを CI のどのステップで作るか、doc を別ジョブにするか(U-8)
  - 実機の確認手順(人がすること)
- 結果は `docs/results/phase03.md` の「Step 0 の結果」に書く
- 作業計画(Step 1 以降の一覧。Step ごとにマージ条件と依存する Step)を提示する。
  表示(LVGL・スナップショット)と回路図は別々に使える成果物なので、**分割案(例: 03a 表示とスナップショット / 03b 回路図と ERC)を出す**
- PR を出して承認を待つ(マージが承認)

<!-- 以下は見込み。Step 0 の作業計画で確定する(分割する場合は子の prompt に振り分ける) -->

## Step 1: 表示の HAL と LVGL(ホスト、ウィンドウなし)

- やること: LVGL の取り込み、表示の HAL インターフェース、ホストのメモリ上のバックエンド、確認用の仮の画面。描画結果を検査する単体テスト
- マージ条件: 追加のみ(`kyou-host` の `main` からはまだ呼ばない)
- 完了確認: `scripts/run.sh test` が通る

## Step 2: 画面スナップショット

- やること: ホストのバックエンドから PNG を出すタスク(例: `scripts/run.sh snapshot` → `build/doc/screens/`)
- マージ条件: 追加のみ(新しいタスク。`ci` からはまだ呼ばない)
- 完了確認: 同じ入力で同じ PNG ができる。PNG を `captures/phase03/` に置いて目で確認

## Step 3: ホストの SDL ウィンドウ

- やること: SDL のバックエンドと `run-host` での表示
- マージ条件: 動作変更(`run-host` でウィンドウが開く。CI はウィンドウなしのまま)
- 完了確認: 開発機で `scripts/run.sh run-host` のウィンドウに仮の画面が出る(画面の写真またはスクリーンショットを `captures/phase03/`)

## Step 4: QEMU の仮想パネル

- やること: `esp_lcd_qemu_rgb` のバックエンド(128×64 1bit → RGB565 拡大)と、`sim-test` での確かめ
- マージ条件: 動作変更(ファームウェアが QEMU で画面を出す。`sim-test` で確かめる)
- 完了確認: `scripts/run.sh sim-test` が通る

## Step 5: 実機の OLED(承認)

- やること: SSD1315 のバックエンド(I2C、GPIO22/23)。書き込みと確認は**人の承認を得てから**
- マージ条件: 動作変更
- 完了確認: 実機の OLED に仮の画面が出る(写真を `captures/phase03/`)。`monitor` のログ

## Step 6: 回路図と ERC

- やること: KiCad のイメージ(U-3)、`docs/hw/kicad/` に OLED までの回路図、ERC と PDF/SVG を出すタスク(例: `scripts/run.sh schematic`)、CI のステップ
- マージ条件: 動作変更(CI で ERC が走る)
- 完了確認: `scripts/run.sh schematic` で ERC が通り、SVG/PDF ができる。わざと未接続にすると ERC が失敗する

## Step 7: 設計書への取り込みと整合

- やること: スナップショットと回路図を `book.yaml` の生成の章として `doc` に差し込む。CI に snapshot のステップ。U-8 の測り直し。
  設計書(05・04・03・08)、新しい ADR、`.vscode/tasks.json`、REQ の受け入れ基準と状態、wiring.md と回路図の突き合わせ
- マージ条件: 動作変更(PDF に画像が入る)+ 文書
- 完了確認: CI の artifact の PDF に画面スナップショットと回路図が入っている

## 完了条件

- 対象 REQ の受け入れ基準:
  - [REQ-101](../requirements/REQ-101.md): Linux 上でビルド・実行できる(SDL ウィンドウ)
  - [REQ-111](../requirements/REQ-111.md): LVGL の画面を PNG に出力できる / 設計書の PDF に自動で取り込まれる
  - [REQ-112](../requirements/REQ-112.md): 回路図が `docs/hw/kicad/` にあり、CI で ERC が通る / 回路図の PDF/SVG が設計書に自動で取り込まれる / wiring.md と食い違いがない
- 同じ UI コードで、ホスト・QEMU・実機に仮の画面が出る([ADR-0003](../adr/0003-ui-lvgl.md))
- `scripts/run.sh ci` が手元で通り、GitHub Actions も通る

## 範囲外

- 本番の画面レイアウト、日本語フォント(phase07、[REQ-001](../requirements/REQ-001.md))
- 入力(ボタン・キー・UART 注入)と LED、それらの回路図(phase04、[REQ-107](../requirements/REQ-107.md))
- 基板(PCB)のレイアウト(M2)
- mermaid などの図の扱い([REQ-108](../requirements/REQ-108.md) の未確定事項のまま)

<!-- 承認(確定)後は本文を書き換えない。範囲の変更・Step 0 の承認内容は Addendum として末尾に追記する -->
