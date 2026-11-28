---
id: ADR-0011
title: 実機への書き込みとシリアルモニタはビルダーコンテナ内で行う
status: accepted
date: 2026-11-28
reqs: [REQ-103, REQ-104]
supersedes:
---

## 背景

実機(ESP32-DevKitC-VE、USB-UART は CP2102N)への書き込みとシリアルログの取得を、run.sh のタスクにする必要があった。
ホストに esptool などを入れない方針(ADR-0001、親フェーズの決定 4)と、常駐タスクとしてログを `logs/monitor.log` に残す規約
(`docs/workflow.md` §5)の両方を満たす方式を決める(調査: `docs/results/phase01b.md`「Step 0 の結果」)。

## 選択肢

1. コンテナ内の esptool と pyserial の小さなスクリプト。デバイスは `--device` と `--group-add <デバイスの gid>` で渡す
   — ホストに何も入れない / docker のオプションが要る
2. `idf.py flash` / `idf.py monitor` — IDF 標準 / monitor は TTY が要り、常駐タスクのログと相性が悪い。flash は再ビルドが走りうる
3. ホストの esptool / miniterm — 手軽 / ホストの環境に依存する

## 決定

1 を採る。

- ポート: `ESPPORT`(`.env.local` に書ける)。未設定なら `/dev/serial/by-id/` がちょうど 1 つのときにそれを使い、それ以外はエラーで止める(`scripts/lib/esp_port.sh`)
- 書き込み(`flash`): `esptool.py write_flash @flash_args`(`build/firmware/flash_args`。再ビルドしない)。モニタが動いていれば先に止める
- モニタ(`monitor.daemon`): `scripts/lib/serial_monitor.py`。起動時に EN をパルスしてリセットし、行単位で出す。ANSI のカラーコードと CR は落とす。
  コンテナ名 `kyou-board-monitor-<uid>`、停止時は trap で `docker rm -f`(`sim.daemon` と同じ形)
- 読み出し(`backup-flash`): `esptool.py read_flash`。保存先は `CAPTURE_DIR`(git 管理外)
- フラッシュ容量の設定は 4MB のまま(実物は 8MB。保存を設計する phase08 で見直す)

## 理由と影響

- 手元と同じイメージ・同じ esptool で、書き込みの結果が環境に左右されない
- `in_builder` は `-u uid:gid` で起動するため、デバイスのグループは `--group-add` で明示的に渡す必要がある(渡さないと権限エラー)
- CI のランナーには実機がないので、これらのタスクは `ci` に入れない
- 別の USB-UART(例: CH340)のボードでも `ESPPORT` を指定すれば同じタスクで動く見込み(未確認)
