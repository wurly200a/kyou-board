---
id: ADR-0024
title: Wi-Fi の認証情報はビルド時に .env.local から渡し、値そのものを検査する
status: accepted
date: 2026-12-13
reqs: [REQ-110, REQ-005]
supersedes:            # Wi-Fi の認証情報の渡し方は ADR-0037 で置き換えた(2026-12-30)。値そのものの検査と、go-han の値の渡し方(ADR-0034)は今も有効
---

## 背景

実機は Wi-Fi で NTP につなぐ([REQ-005](../requirements/REQ-005.md))。Wi-Fi の SSID とパスワードは、リポジトリにも CI の成果物(`firmware` の artifact、Release の zip)にも入れてはいけない([REQ-110](../requirements/REQ-110.md))。
認証情報や設定の保存(NVS など)は phase09。

## 選択肢

渡し方:

1. ビルド時: `.env.local` の値から、ビルドのディレクトリ(git 管理外)にヘッダを作ってファームウェアに入れる — 保存の仕組みが要らない / 値を変えたらビルドし直す
2. 実行時: UART のコマンドで渡して NVS に保存する — ビルドし直さずに変えられる / 保存(phase09)が要る。シリアルのログ(`captures/`)にパスワードが残るおそれ
3. `sdkconfig` の値(menuconfig) — ESP-IDF の普通のやり方 / `sdkconfig.defaults` に書くと事故でコミットしやすい

確かめる手段:

1. 自前の検査: `.env.local` の値そのものを、追跡中のファイルと履歴から探す — 依存なし / Wi-Fi 以外の秘密は見つけない
2. gitleaks などの道具 — 秘密の形をした文字列を広く探せる / コンテナのイメージ(依存)が増える

## 決定

渡し方は 1、確かめる手段は 1(wurly200a の同意、会話、2026-12-13。phase07 Step 0 の決めること 4・5)。

- `.env.local` に `KYOU_WIFI_SSID` と `KYOU_WIFI_PASSWORD` を書く。`scripts/run.sh build` が `scripts/lib/wifi_credentials.py` で `build/secrets/wifi_credentials.h`(権限 600)を作り、`-D KYOU_SECRETS_DIR` でファームウェアに渡す。値はコンテナの環境変数・コマンドラインに出さない。ビルドのログには `wifi credentials: none` / `from .env.local` だけを出す。
- 認証情報がなければ Wi-Fi を使わない(ログ `kyou-board net: no wifi credentials`)。CI はこの形でビルドする。CI で `KYOU_WIFI_*` があれば、`build` と `secret-scan` が失敗する。
- ファームウェアは SSID もパスワードもログに出さない。ESP-IDF の Wi-Fi ライブラリは INFO のログに SSID を出すので、タグ `wifi` のログを警告以上にする(phase07 Step 5 の実機で見つけた)。Wi-Fi の設定は RAM に置き、NVS に書かない(`esp_wifi_set_storage(WIFI_STORAGE_RAM)`)。
- 検査はタスク `scripts/run.sh secret-scan`(`ci.sh` と CI の `check` のジョブ): `.env.local` が git に無視されていること、`.env.local` の値が追跡中のファイルと全ブランチの履歴にないこと、CI が `KYOU_WIFI_*` を持たないこと。値は表示しない。

## 理由と影響

- このプロジェクトの秘密は Wi-Fi の値だけなので、値そのものを探せば漏れを確実に見つけられる(phase07 Step 4 で、追跡中のファイルと履歴に入れた値を見つけることを確かめた)。秘密が増えたら(M2 のクラウドの鍵など)、道具を足すかを見直す。
- 手元の `build/firmware/kyou-board.bin` と `build/secrets/` には値が入る(git 管理外)。これらを人に渡さない。
- Step 0 では検査を `scripts/run.sh check` に足す案だったが、`check` はハーネスの検査(`docs/workflow.md` §7。変えるなら `harness-change/` のブランチ)なので、プロジェクトのタスクに分けた。
- Wi-Fi を入れるとアプリは約 1.12 MB(ダミーの値で測った。0x111d60 バイト)で、ADR-0023 の 2 MB の領域に入る。
