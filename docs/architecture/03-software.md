---
reqs: [REQ-101, REQ-102, REQ-004]
state: draft
---

# 4. ソフトウェア構成

## 層

| 層 | 責務 | ハードウェア依存 |
|---|---|---|
| アプリ層 | 画面遷移、通知の判断、「済み」操作 | なし |
| サービス層 | 収集ルールとスケジューラ、時刻、設定 | なし |
| HAL | 表示、入力、LED、時刻源、ネットワーク、保存 | インターフェースのみ |
| ターゲット実装 | HAL の実装(ホスト / QEMU / 実機) | あり |

- アプリ層・サービス層はホストの単体テスト(GoogleTest, ADR-0007)で検証する。
- HAL のインターフェースは phase03〜09 で順に定義する。表示は phase03 で定義した(`kyou::ui::DisplaySink`。06 章、ADR-0013)。入力のイベント(`kyou::ButtonEvent`)と LED(`kyou::Led`)は phase05a で core に定義した(06 章)。

## ディレクトリ構成(phase01a で決定、phase03 で ui/ を追加、ソースを src/ の下に移動)

| 場所 | 中身 |
|---|---|
| `VERSION` | 版(1 行)。ホストは CMake の project VERSION、ファームウェアは PROJECT_VER に読み込む |
| `src/` | プロジェクトのソース(docs/workflow.md §5「ディレクトリの置き方」) |
| `src/core/` | ハードウェアに依存しない C++(C++20。ADR-0021)。`CMakeLists.txt` で `ESP_PLATFORM` を見て、ESP-IDF のコンポーネント(`idf_component_register`)と普通のライブラリ(`kyou_core`)を切り替える |
| `src/core/include/kyou/` | 公開ヘッダ(起動ログ、入力のイベント、LED の HAL) |
| `src/rules/` | 収集ルールのデータ(`default.rules`。ADR-0022)。ホストの単体テストが読む。ファームウェアへの埋め込みは phase08 |
| `src/ui/` | 画面(LVGL 9.6.0)と表示の HAL(`DisplaySink`)。core と同じく ESP-IDF のコンポーネント / 普通のライブラリ(`kyou_ui`) |
| `src/ui/lv_conf.h` | LVGL の設定(ホストとファームウェアで共有) |
| `src/ui/idf_component.yml` | ファームウェアの依存(LVGL、`esp_lcd_qemu_rgb`)。ホストは `CMakeLists.txt` の FetchContent(同じ版) |
| `src/firmware/` | ESP-IDF のプロジェクト(ESP32)。`EXTRA_COMPONENT_DIRS` で `../core` と `../ui` を取り込む |
| `src/firmware/main/` | `app_main`、表示の実装(QEMU の仮想パネル、実機の OLED)、入力のタスク |
| `src/firmware/sdkconfig.defaults` | 設定の正(`sdkconfig` は `build/firmware/` に生成し、コミットしない) |
| `src/firmware/dependencies.lock` | component manager の版の固定(`managed_components/` はコミットしない) |
| `src/host/` | ホスト(Linux)用の CMake のプロジェクト。`add_subdirectory` で `../core`、`../ui` を取り込む |
| `src/host/main.cpp` | 実行ファイル `kyou-host`(SDL のウィンドウ) |
| `src/host/snapshot.cpp`、`png.*` | 画面スナップショット `kyou-snapshot` |
| `src/host/display_*` | 表示の実装(メモリ、SDL) |
| `src/host/tests/` | 単体テスト `host_tests`(GoogleTest) |
| `docker/builder-host/` | ホスト用のビルダー(ビルダー + `libsdl2-dev`。ADR-0014) |
| `build/host/`、`build/firmware/` | 出力(git 管理外) |

- QEMU と実機は**同じファームウェア**を使う。起動ログのターゲット名はチップ名(`target=esp32`)で、
  QEMU かどうかはファームウェアではなく実行側(タスク)が区別する。
- 起動ログの形は `kyou::hello_message()` が決める(例: `kyou-board hello target=host version=0.1.0`)。スモークテストはこの行で判定する。

## 未確定
- イベントループ / タスク構成(FreeRTOS タスクとホストのループの対応)— phase03〜05
