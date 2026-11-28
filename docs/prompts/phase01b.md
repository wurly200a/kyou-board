# Phase 01b: 実機への書き込みとシリアルモニタ

- 作成日: 2026-11-28
- 対象 REQ: [REQ-103](../requirements/REQ-103.md), [REQ-104](../requirements/REQ-104.md)
- 設計書更新範囲: `docs/architecture/08-build-test-ci.md`(書き込み・モニタのタスク、デバイスの渡し方)、`docs/architecture/04-hardware.md`(USB シリアルの事実が分かれば)、ADR-0011
- 親フェーズ: `docs/prompts/phase01.md`(Step 0 の結果: `docs/results/phase01.md`)。直前の子: `docs/results/phase01a.md`

## 目的

phase01a で作ったファームウェアを、ビルダーコンテナから ESP32-DevKitC-VE に書き込み、シリアルログを `logs/monitor.log` に残せるようにする。
シリアルモニタは常駐タスクとして起動・停止できる。

## 前提・既知の事実

- 親の決定 4: 書き込み・モニタは**コンテナ内**で行う(ホストに esptool を入れない)
- ビルダーイメージ: `ghcr.io/wurly200a/builder-esp32/esp-idf-v5.5-qemu:5.5.5`(ESP-IDF v5.5.5、同梱の esptool は v4 系で、サブコマンドは `merge_bin` のように下線)。ADR-0010
- `in_builder` は `-u <uid>:<gid>`、`HOME=/tmp` で起動する。追加の docker オプションは `BUILDER_DOCKER_OPTS` で渡せる(`sim.daemon` が `--name` で使用)
- ファームウェア: `scripts/run.sh build` → `build/firmware/kyou-board.bin`。起動ログは `kyou-board hello target=esp32 version=<VERSION>`(QEMU と同じ。期待文字列は `scripts/lib/qemu.sh` の `KYOU_HELLO_EXPECT`)
- 常駐タスクの規約: `<task>.daemon.sh`、停止は `scripts/run.sh stop <task>`。`sim.daemon.sh` がコンテナ名 + trap で `docker rm -f` する形の手本
- ボード: ESP32-DevKitC-VE(ESP32-WROVER-E)。`docs/hw/wiring.md`
- 手元の PC には `/dev/ttyUSB0` がある(2026-11-28 時点。このボードかどうかは未確認)
- 実行は既定で herdr のペイン(`RUN_BACKEND=auto`)。常駐タスクはタスク名のペイン(`monitor`)に出る
- 実機への書き込みは CI では行わない(CI のランナーに実機はない)

## Step 0: 調査・計画(ここまでやって止まる)

- 調べること
  - `/dev/ttyUSB0` の正体(USB-UART のチップ、by-id のパス)と、ユーザーのグループ(`dialout` など)・デバイスのパーミッション
  - コンテナからの書き込み可否: `--device` と `--group-add`(uid 指定で起動するため、グループの渡し方)で esptool の `chip_id` / `flash_id` が読めるか(**書き込みはしない**)
  - フラッシュ容量(`flash_id` の結果)と、`sdkconfig.defaults` の 4MB 設定が合うか
- 決めること(選択肢と推奨を提示)
  - ポートの指定方法(既定値、`.env.local` の `ESPPORT`、by-id のパス)
  - シリアルモニタの実装(`idf.py monitor` はコンテナ内で TTY が要る / `pyserial` の `miniterm` / 自前の小さな読み出しスクリプト)。ログの行が `logs/monitor.log` に素直に残り、`stop` で止まるもの
  - 書き込みとモニタが同じポートを取り合う場合の扱い(書き込み前にモニタを止める等)
- 結果は `docs/results/phase01b.md` の「Step 0 の結果」に書く
- 作業計画を提示し、承認を待つ

## Step 1: 書き込みタスクとモニタの常駐タスク

- やること: `scripts/tasks/flash.sh`(`in_builder` 経由で書き込み)と `scripts/tasks/monitor.daemon.sh`(シリアルを読み続け、出力をそのまま流す)。
  ポートと docker オプションは Step 0 の決定どおり。ADR-0011(書き込み・モニタの方式)
- 完了確認: `scripts/run.sh check` が通る / 実機なしでも分かりやすいエラーで止まる(ポートがない場合)

## Step 2: 実機での確認(承認)

- やること: 人の承認を得てから、書き込み → `scripts/run.sh monitor` → `logs/monitor.log` に hello の行 → `scripts/run.sh stop monitor`。
  ボードのリセットで hello が再度出ることも見る。証拠は `captures/phase01b/`
- 完了確認: `logs/monitor.log` に `kyou-board hello target=esp32 version=0.1.0`。`stop monitor` 後にコンテナとペインのプロセスが残らない

## Step 3: 設計書・タスク・REQ の整合

- やること: `docs/architecture/08-build-test-ci.md` のタスク表、`.vscode/tasks.json` に flash / monitor / stop monitor、必要なら `04-hardware.md`
- 完了確認: `scripts/run.sh ci` が通る(CI は実機なしのまま)

## 完了条件

- 対象 REQ の受け入れ基準:
  - [REQ-103](../requirements/REQ-103.md): ビルダーコンテナでビルドし、実機に書き込める。実機のシリアルログを取得できる
  - [REQ-104](../requirements/REQ-104.md): ホスト・QEMU・実機のログが `logs/<task>.log` に残る。常駐タスク(QEMU、シリアルモニタ)を起動・停止できる
- `scripts/run.sh ci` が手元で通り、GitHub Actions も通る
- `docs/results/phase01b.md` に REQ ごとの根拠を書く

## 範囲外

- 表示(OLED)・入力・Wi-Fi(phase03 以降)
- CI での実機テスト
- フラッシュの暗号化・セキュアブート

<!-- 承認(確定)後は本文を書き換えない。範囲の変更・Step 0 の承認内容は Addendum として末尾に追記する -->

## Addendum 2026-11-28: Step 0 の承認

- Step 0 の結果: `docs/results/phase01b.md`「Step 0 の結果」
- 決定 1〜6 はすべて推奨の A:
  ポートは `ESPPORT`(未設定なら by-id がちょうど 1 つのとき)/ モニタは pyserial の小さなスクリプト(行単位、ANSI を落とす、起動時リセット)/
  `flash` はモニタが動いていれば止める / 書き込みは `esptool.py write_flash @flash_args` / フラッシュ容量は 4MB のまま / 書き込み前に 8MB をバックアップ(`captures/phase01b/backup/`)
- ボード上の既存のファームウェア(Zephyr)は上書きしてよい(人が承認)
- Step 1〜3 は本文のまま。分割しない
