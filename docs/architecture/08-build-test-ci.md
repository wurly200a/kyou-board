---
reqs: [REQ-104, REQ-105, REQ-106, REQ-108, REQ-109]
state: draft
---

# 9. ビルド・テスト・CI

## 実行の窓口

- すべての実行は `scripts/run.sh <task>` 経由。ログは `logs/<task>.log`。
- CI(GitHub Actions)の各ステップは `scripts/run.sh <task>` で、並びは `scripts/tasks/ci.sh` と同じ。手元の `scripts/run.sh ci` が通れば CI も通る。

## コンテナ

| 用途 | イメージ | ADR |
|---|---|---|
| ファームウェアのビルド、QEMU | `ghcr.io/wurly200a/builder-esp32/esp-idf-v5.5` | 0001 |
| 設計書の PDF 化 | pandoc を含む文書用イメージ(phase02 で決定) | 0008 |
| 回路図の ERC・出力 | kicad-cli を含むイメージ(phase03 で決定) | 0009 |

## テストの種類

| 種類 | ターゲット | 例 |
|---|---|---|
| 単体テスト | ホスト | 収集ルールの計算(GoogleTest) |
| スモークテスト | QEMU | 起動してログに期待文字列が出る |
| シナリオテスト | QEMU | UART でボタンを注入し、ログ・画面を確認 |
| 実機確認 | 実機 | 人が手順に沿って確認し、results に記録 |

## 成果物

- PR ごと: ログ、設計書 PDF(artifact)
- マイルストーンのタグ: Release(ファームウェア、設計書 PDF)
