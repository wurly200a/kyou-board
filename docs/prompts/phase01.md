# Phase 01: 開発基盤(3 ターゲットで "hello")

- 作成日: 2026-11-28
- 対象 REQ: [REQ-101](../requirements/REQ-101.md), [REQ-102](../requirements/REQ-102.md), [REQ-103](../requirements/REQ-103.md), [REQ-104](../requirements/REQ-104.md), [REQ-105](../requirements/REQ-105.md), [REQ-106](../requirements/REQ-106.md), [REQ-109](../requirements/REQ-109.md)
- 設計書更新範囲: `docs/architecture/03-software.md`(ディレクトリ構成)、`docs/architecture/08-build-test-ci.md`(タスク一覧・テスト種別・コンテナ)。必要なら ADR を追加(QEMU の補い方、書き込み方法)
- 親フェーズ: なし

## 目的

同じソースから、ホスト・QEMU・実機の 3 ターゲットで "hello" をログに出せるようにする。
ビルド・テスト・QEMU 実行・書き込み・モニタを `scripts/run.sh` のタスクにし、`run.sh ci` と GitHub Actions を同じ中身で通す。

## 前提・既知の事実

- 言語・FW: C++ / ESP-IDF 5.5(ADR-0001)。ビルダーイメージ `ghcr.io/wurly200a/builder-esp32/esp-idf-v5.5`(`BUILDER_IMAGE` で一元管理)
- 3 ターゲット構成と HAL 境界(ADR-0002)。シミュレーションは Espressif QEMU + ホスト(ADR-0004)
- ホスト単体テストは GoogleTest、テスト名に REQ ID を含める(ADR-0007)
- 既存のハーネス: `scripts/run.sh`(direct / herdr、タスクに `CAPTURE_DIR` を渡す)、`scripts/lib/builder.sh` の `in_builder`、
  タスク `check` / `ci` / `builder-info`、`.github/workflows/ci.yml`(`run.sh ci` を呼ぶだけ、logs・captures を artifact 化)、`.vscode/tasks.json`
- 確認の証拠(シリアルログ等)は `captures/<名前>/`(git 管理外、workflow.md §5)
- 実機: ESP32-DevKitC-VE(ESP32-WROVER-E)。配線は `docs/hw/wiring.md`(このフェーズでは周辺機器は使わない)
- **要確認**: ビルダーイメージのタグ・エントリポイント・QEMU 同梱の有無(`builder.sh` の NOTE)
- LVGL・SDL ウィンドウは phase03 の範囲(ADR-0003)

## Step 0: 調査・計画(ここまでやって止まる)

調べること
- `scripts/run.sh builder-info` で、イメージの取得可否、IDF バージョン、`qemu-system-xtensa` の有無、エントリポイント・ユーザー権限の挙動(`-u` 指定でビルドできるか)を確認する
- ホスト向けのツール(cmake, C++ コンパイラ, GoogleTest の入手方法)がビルダーイメージ内にあるか確認する
- 実機の接続(`/dev/ttyUSB*` 等)と、コンテナからのデバイスアクセスの可否

決めること(選択肢と推奨を提示)
1. ディレクトリ構成: ESP-IDF プロジェクトとホスト用 CMake の共存方法(例: `firmware/` + `host/` + 共通 `core/` コンポーネント)
2. QEMU がイメージにない場合の補い方: イメージ拡張 / タスク内で `idf_tools.py install qemu-xtensa` / 別イメージ(→ ADR)
3. 書き込み・シリアルモニタの実行場所: コンテナ内(`--device` 渡し) / ホストの esptool([REQ-103](../requirements/REQ-103.md) の未確定事項 → ADR)
4. ホストのビルド・テストもビルダーコンテナで行うか([REQ-109](../requirements/REQ-109.md) の趣旨からコンテナを推奨予定)
5. GoogleTest の入手方法: FetchContent / イメージ同梱 / vendoring(依存追加なので承認が必要)
6. QEMU スモークテストの判定方法(タイムアウト付きで起動し、期待文字列をログから検出して終了)
7. [REQ-101](../requirements/REQ-101.md) の「SDL ウィンドウ」基準の扱い: phase01 ではログ出力のみとし、SDL は phase03 に回す(推奨)。
   その場合 [REQ-101](../requirements/REQ-101.md) は本フェーズで implemented にせず、一部達成として results に書く

出力
- 結果は `docs/results/phase01.md` の「Step 0 の結果」に書く
- 作業計画(Step 1 以降の一覧、タスク名・ファイル一覧・CI の steps)を提示する
- 下の Step 1〜7 は暫定。Step が 6 つを超える、または別々に使える成果物が複数あるため、**分割案**(例: 01a ホスト + QEMU + CI / 01b 実機)を Step 0 の結果で判断して出す
- 承認を待つ

## Step 1: ディレクトリ構成と共通 "hello"

- やること: Step 0 で決めた構成を作り、共通の "hello" ロジック(バージョン・ターゲット名を含む 1 行ログ)を置く。`docs/architecture/03-software.md` のディレクトリ構成を更新
- 完了確認: `scripts/run.sh check` が通る / 構成が設計書と一致している

## Step 2: ホストのビルド・実行・単体テスト

- やること: ホスト用のビルド・実行・テストのタスク(例: `build-host`, `run-host`, `test`)を追加。GoogleTest でテストを 1 本以上(例: `Req101_HelloMessage`)
- 完了確認: `scripts/run.sh build-host` / `run-host` でログに "hello" が出る、`scripts/run.sh test` が通る

## Step 3: ファームウェアのビルド

- やること: `in_builder` 経由で ESP32 向けにビルドするタスク(例: `build`)を追加
- 完了確認: `scripts/run.sh build` が通り、ファームウェアのイメージが `build/` に出る

## Step 4: QEMU 実行とスモークテスト

- やること: QEMU の常駐タスク(例: `sim.daemon`)とスモークテスト(例: `sim-test`: 起動 → 期待文字列検出 → 終了コードで判定)を追加。必要なら QEMU の補い方の ADR を書く
- 完了確認: `scripts/run.sh sim-test` が通る / `scripts/run.sh sim` で起動、`scripts/run.sh stop sim` で停止でき、ログが `logs/sim.log` に残る

## Step 5: CI への組み込み

- やること: `ci.sh` の steps に build / test / sim-test を追加、`.vscode/tasks.json` にタスクを足す。`docs/architecture/08-build-test-ci.md` を更新
- 完了確認: 手元で `scripts/run.sh ci` が通る / push 後に GitHub Actions が通り、logs が artifact に残る

## Step 6: 実機への書き込みとシリアルモニタ(承認)

- やること: 書き込みタスク(例: `flash`)とシリアルモニタの常駐タスク(例: `monitor.daemon`)を追加し、人と一緒に実機で確認する。書き込み方法の ADR を書く
- 完了確認: 実機に書き込め、シリアルログに "hello" が出て `logs/monitor.log` に残る。`stop monitor` で停止できる。証拠を `captures/` に置き、手順を results に記録

## Step 7: 設計書・REQ の整合

- やること: 設計書(03, 08)と ADR を最終確認し、未反映があれば status.md に積む
- 完了確認: `scripts/run.sh check` が通る

## 完了条件

- 対象 REQ の受け入れ基準:
  - [REQ-102](../requirements/REQ-102.md): QEMU で同じ FW が起動し、スモークテストが自動判定される(手元・CI とも)
  - [REQ-103](../requirements/REQ-103.md): 実機に書き込み、シリアルログを取得できる
  - [REQ-104](../requirements/REQ-104.md): ホスト・QEMU・実機のログが `logs/<task>.log` に保存され、常駐タスク(QEMU、シリアルモニタ)を起動・停止できる
  - [REQ-105](../requirements/REQ-105.md): CI でビルド・ホスト単体テスト・QEMU スモークテストが走り、ログが artifact に残る
  - [REQ-106](../requirements/REQ-106.md): CI は `run.sh ci` を呼ぶだけで、手元で通れば CI も通る
  - [REQ-109](../requirements/REQ-109.md): ファームウェアのビルドは `in_builder` 経由、イメージは `BUILDER_IMAGE` で一元管理
  - [REQ-101](../requirements/REQ-101.md): Step 0 の決定 7 に従う(SDL 以外の基準: ホストのビルド・実行・単体テストが run.sh タスクになっている)
- `scripts/run.sh ci` が手元で通り、GitHub Actions も通る
- `docs/results/phase01.md` に実機確認の手順と結果を記録

## 範囲外

- LVGL・SDL ウィンドウ・OLED 表示(phase03)
- 入力・LED(phase04)、Wi-Fi / open_eth(phase06)
- 設計書の PDF 化・トレーサビリティ生成(phase02)

<!-- 承認(確定)後は本文を書き換えない。範囲の変更・Step 0 の承認内容は Addendum として末尾に追記する -->

## Addendum 2026-11-28: Step 0 の承認

- Step 0 の結果: `docs/results/phase01.md`「Step 0 の結果」
- **分割する**。親 phase01 は傘として残し、子に分ける(2 つ目の子は 01a を閉じてから prompt を作る)
  - 01a: ビルダー対応、ホスト・FW ビルド、QEMU スモークテスト、CI — [REQ-101](../requirements/REQ-101.md)(一部)、[REQ-102](../requirements/REQ-102.md)、[REQ-105](../requirements/REQ-105.md)、[REQ-106](../requirements/REQ-106.md)、[REQ-109](../requirements/REQ-109.md)
  - 01b: 実機への書き込み、シリアルモニタ、常駐タスクの起動・停止 — [REQ-103](../requirements/REQ-103.md)、[REQ-104](../requirements/REQ-104.md)
- 決定 1: ディレクトリは `core/` `firmware/` `host/`(推奨どおり)
- 決定 2: **A(ビルダーイメージを拡張)**。サイズ増は約 94MB(展開後)。builder-esp32 は公開済みタグを作り直さない運用のため、
  派生イメージ `esp-idf-v5.5-qemu` として人が追加・公開した(`ghcr.io/wurly200a/builder-esp32/esp-idf-v5.5-qemu:5.5.5`)。`BUILDER_IMAGE` はタグで固定する
- 決定 3〜6: 推奨どおり(書き込み・モニタはコンテナ内、ホストのビルド・テストもコンテナ、GoogleTest はイメージの `libgtest-dev`、QEMU スモークテストは期待文字列の検出で判定)
- 決定 7: [REQ-101](../requirements/REQ-101.md) の SDL ウィンドウは phase03 に回す。phase01 ではログ出力のみ
