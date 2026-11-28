---
reqs: [REQ-103, REQ-104, REQ-105, REQ-106, REQ-108, REQ-109]
state: draft
---

# 9. ビルド・テスト・CI

## 実行の窓口

- すべての実行は `scripts/run.sh <task>` 経由。ログは `logs/<task>.log`。
- CI(GitHub Actions)の各ステップは `scripts/run.sh <task>` で、並びは `scripts/tasks/ci.sh` と同じ。手元の `scripts/run.sh ci` が通れば CI も通る。
  ci の手順は `check` → `test` → `build` → `sim-test`(`scripts/tasks/ci.sh`)。GitHub Actions では、その前にビルダーイメージの取得を別ステップにしている。
  ビルダーイメージは展開後に約 16GB あるが、GitHub の標準ランナー(ubuntu-latest)は空きが 87GB あり、そのまま取得できる(2026-11-28 確認)。

## タスク(phase01b 時点)

| タスク | 内容 | 出力 |
|---|---|---|
| `build-host` | ホスト用にビルド(CMake + Ninja、コンテナ内) | `build/host/` |
| `run-host` | ホストの実行ファイルを実行 | ログに hello の行 |
| `test` | ホストの単体テスト(GoogleTest、ctest) | テスト結果 |
| `build` | ファームウェアのビルド(`idf.py`、コンテナ内) | `build/firmware/` |
| `sim`(常駐) | QEMU でファームウェアを動かし続ける。停止は `run.sh stop sim` | `logs/sim.log` |
| `sim-test` | QEMU のスモークテスト(フラッシュイメージを作って起動し、hello の行が出たら成功) | 終了コード |
| `flash` | 実機に書き込む(`esptool.py write_flash @flash_args`、コンテナ内。再ビルドしない。モニタが動いていれば止める) | 終了コード |
| `monitor`(常駐) | 実機のシリアルログを読み続ける(起動時にリセット。`--no-reset` も可)。停止は `run.sh stop monitor` | `logs/monitor.log` |
| `backup-flash` | 実機のフラッシュを読み出す(読み取りのみ。既定 8MB) | `CAPTURE_DIR` の `.bin` |

`build` 以外の実機のタスクは CI に入れない(ランナーに実機がない)。

## 実機との接続(ADR-0011)

- ポートは `ESPPORT`(`.env.local` に書ける)。未設定なら `/dev/serial/by-id/` がちょうど 1 つのときにそれを使う(`scripts/lib/esp_port.sh`)。
- コンテナには `--device <ポート>` と `--group-add <デバイスの gid>` を付けて渡す(`in_builder` は `-u uid:gid` で起動するため、グループを明示する)。
- モニタは `scripts/lib/serial_monitor.py`(pyserial)。ANSI のカラーコードと CR を落として行単位で出す。

## コンテナ

| 用途 | イメージ | ADR |
|---|---|---|
| ファームウェアのビルド、ホストのビルド・単体テスト、QEMU、実機への書き込み・モニタ | `ghcr.io/wurly200a/builder-esp32/esp-idf-v5.5-qemu:5.5.5`(QEMU・GoogleTest 入りの派生版) | 0001, 0010, 0011 |
| 設計書の PDF 化 | pandoc を含む文書用イメージ(phase02 で決定) | 0008 |
| 回路図の ERC・出力 | kicad-cli を含むイメージ(phase03 で決定) | 0009 |

## テストの種類

| 種類 | ターゲット | 例 |
|---|---|---|
| 単体テスト | ホスト | 収集ルールの計算(GoogleTest。テスト名に REQ ID: `Req101_HelloMessage`) |
| スモークテスト | QEMU | 起動してログに期待文字列が出る(`sim-test`、既定のタイムアウト 30 秒) |
| シナリオテスト | QEMU | UART でボタンを注入し、ログ・画面を確認 |
| 実機確認 | 実機 | 人が手順に沿って確認し、results に記録 |

## 成果物

- PR ごと: ログ、設計書 PDF(artifact)
- マイルストーンのタグ: Release(ファームウェア、設計書 PDF)
