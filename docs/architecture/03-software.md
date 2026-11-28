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
- HAL のインターフェースは phase03〜08 で順に定義する。

## ディレクトリ構成(phase01a で決定)

```
VERSION       版(1 行)。ホストは CMake の project VERSION、ファームウェアは PROJECT_VER に読み込む
core/         ハードウェア非依存の C++。CMakeLists.txt で ESP_PLATFORM を見て
              ESP-IDF コンポーネント(idf_component_register)/ 普通のライブラリ(kyou_core)を切り替える
  include/kyou/   公開ヘッダ
  src/
firmware/     ESP-IDF プロジェクト(ESP32)。EXTRA_COMPONENT_DIRS で ../core を取り込む
  main/       app_main
  sdkconfig.defaults   設定の正(sdkconfig は build/firmware/ に生成し、コミットしない)
host/         ホスト(Linux)用の CMake プロジェクト。add_subdirectory(../core)
  main.cpp    実行ファイル kyou-host
  tests/      単体テスト host_tests(GoogleTest)
build/host, build/firmware   出力(git 管理外)
```

- QEMU と実機は**同じファームウェア**を使う。起動ログのターゲット名はチップ名(`target=esp32`)で、
  QEMU かどうかはファームウェアではなく実行側(タスク)が区別する。
- 起動ログの形は `kyou::hello_message()` が決める(例: `kyou-board hello target=host version=0.1.0`)。スモークテストはこの行で判定する。

## 未確定
- イベントループ / タスク構成(FreeRTOS タスクとホストのループの対応)— phase03〜04
