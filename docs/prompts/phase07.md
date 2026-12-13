# Phase 07: 時刻とネットワーク

- 作成日: 2026-12-13
- 対象 REQ: [REQ-005](../requirements/REQ-005.md), [REQ-110](../requirements/REQ-110.md)
- 設計書更新範囲: `docs/architecture/06-time-network.md`(時刻の HAL、ネットワーク、JST、未同期のときの動き、認証情報の渡し方)、`docs/architecture/03-software.md`(HAL の表)、`docs/architecture/08-build-test-ci.md`(QEMU のネットワークとテスト)。秘密情報の渡し方と時刻の取り方は ADR にする
- 成果物の更新: 組み立て・試し方のガイド(Wi-Fi の認証情報の設定、時刻の同期を確かめる)、設計書の PDF、ファームウェア。README の先頭(できること)は close で判断する。どの Step で更新するかは Step 0 で決める
- 親フェーズ: なし

## 目的

3 ターゲットで今の日時(JST)を得られるようにする。実機は Wi-Fi、QEMU は open_eth でネットワークにつなぎ、NTP で時刻を同期する。ホストは PC の時計を使う。
Wi-Fi のパスワードなどの秘密情報は、リポジトリにも CI の成果物にも入れずにビルド・実行でき、入っていないことを確かめる手段を持つ。

## 前提・既知の事実

- 方針(ADR-0005、`docs/architecture/06-time-network.md`): ネットワークは、実機は Wi-Fi、QEMU は open_eth(エミュレートされた Ethernet)。アプリからは esp_netif 経由で区別しない。時刻は NTP、タイムゾーンは JST。認証情報は `.env.local`(手元)/ CI の secrets から渡す
- QEMU と実機は同じファームウェアで、QEMU かどうかは起動時に分かる(phase05a。`qemu.open()`)。今の QEMU の起動(`scripts/lib/qemu.sh` の `QEMU_RUN`)には NIC の指定がない
- `.env.local` は git 管理外で、`scripts/run.sh` が読み込む(コマンドラインの環境変数が優先)。`.gitignore` には `.env.local`、`*.secret`、`secrets/` がある。CI の workflow はまだ secrets を使っていない
- CI の成果物 `firmware`(実行ごと)と Release の zip には、秘密情報を入れてはいけない([REQ-110](../requirements/REQ-110.md)。`docs/deliverables.md`)
- 日付の計算は C++20 の `std::chrono` の暦(ADR-0021)。収集ルールは日付(`year_month_day`)を引数で受け取る(phase06。表示につなぐのは phase08、U-24)
- 実機は ESP32-DevKitC-VE(ESP32-WROVER-E)。外付けの RTC はない。書き込みと動作確認は Ubuntu native の今の環境(`scripts/run.sh build` → `flash` → `monitor`)
- 取り込む `proposed` の REQ はない(2026-12-13 時点で `proposed` の REQ はなし)。「フェーズ未割当の課題」から移すものもない

## Step 0: 調査・計画(ここまでやって止まる)

- 調べること(測れるものは測る)
  - QEMU の open_eth: ESP-IDF 5.5 の設定(`CONFIG_ETH_USE_OPENETH` など)と QEMU の起動オプション(`-nic user,model=open_eth`)で、ビルダーのコンテナの中から DHCP と NTP が通るか。GitHub Actions の CI でも通るか
  - Wi-Fi と open_eth の両方を 1 つのファームウェアに入れたときのサイズと、起動時の切り替え方
  - JST の扱い: ESP-IDF の `TZ`(`JST-9`)を使うか、core で UTC に 9 時間を足して日付にするか(日本は夏時間がない)。ホストの時計の読み方
  - 実機の Wi-Fi: wurly200a の環境(2.4 GHz の SSID があるか、認証の方式)。分からないことは「不明」として聞く
- 決めること(選択肢と推奨を出す)
  1. 時刻の HAL の形(今の日時と、同期済みかどうか)と置き場所。テストで時刻を差し替える方法
  2. 同期できないとき・同期するまでの動き(ログ、再試行の間隔)。表示は phase08 だが、何を渡すかはここで決める([REQ-005](../requirements/REQ-005.md) の受け入れ基準 4)
  3. 電源断のあとの時刻(RTC なし): 起動のたびに同期し直すか、ほかの手段を取るか([REQ-005](../requirements/REQ-005.md) の未確定事項)
  4. Wi-Fi の認証情報をファームウェアに渡す方法: ビルド時に `.env.local` から埋め込む(生成物は git 管理外)/ 実行時に UART のコマンドで渡して保存する(保存は phase09)など。CI のビルドでは認証情報なしでビルドする
  5. 秘密情報が入っていないことを確かめる手段: `check` で追跡中のファイルと CI の成果物を調べる / 既存の道具(gitleaks など。依存の追加なので承認が要る)
  6. QEMU のテスト: `sim-test` で時刻の同期を確かめるか。外のネットワークに頼るとテストが不安定になるので、手元の NTP の代わり(コンテナ内のサーバなど)を使うか
- 結果は `docs/results/phase07.md` の「Step 0 の結果」に書く
- 作業計画(Step 1 以降の一覧。Step ごとにマージ条件と依存する Step)を提示する。
  Step が 6 つを超える、または別々に使える成果物が複数あるなら分割案も出す(例: 07a 時刻の HAL・ホスト・QEMU の open_eth と NTP / 07b 実機の Wi-Fi と秘密情報)
- PR を出して承認を待つ(マージが承認)

## Step 1: 時刻の HAL とホスト(仮)

- やること: core に時刻の HAL のインターフェースと JST の日付への変換、ホストの実装(PC の時計)。単体テスト
- マージ条件: 追加のみ、または動作変更(ホストの起動ログに日時を出す場合)
- 完了確認: `scripts/run.sh test` が通る

## Step 2: QEMU の open_eth と NTP(仮)

- やること: ファームウェアに esp_netif と SNTP、QEMU では open_eth でつなぐ。QEMU の起動に NIC を足す。`sim-test` で同期のログを確かめるか(Step 0 で決める)
- マージ条件: 動作変更
- 完了確認: `scripts/run.sh sim-test` が通る(CI も)

## Step 3: 秘密情報の渡し方と確認の手段(仮)

- やること: Wi-Fi の認証情報を `.env.local` からファームウェアに渡す仕組み(CI では渡さない)、秘密情報が入っていないことを確かめる手段
- マージ条件: 追加のみ(認証情報がなければ Wi-Fi を使わない)
- 完了確認: `scripts/run.sh ci` が通る。確かめる手段が、わざと入れた値を見つける

## Step 4: 実機の Wi-Fi と NTP(承認)(仮)

- やること: wurly200a が `.env.local` に認証情報を書いて実機に書き込み、Wi-Fi につないで時刻が同期することを確かめる
- マージ条件: 動作変更 / 文書のみ
- 完了確認: wurly200a の確認(シリアルのログ)

## Step 5: 設計書・ガイド(仮)

- やること: 設計書(06・03・08 章)、ADR、ガイド(認証情報の設定、同期の確かめ方)を更新し、REQ を verified にする
- マージ条件: 文書のみ
- 完了確認: `scripts/run.sh ci` が通る

Step の分け方とマージ条件は Step 0 の作業計画で確定する。

## 完了条件

- [REQ-005](../requirements/REQ-005.md) の受け入れ基準: NTP で同期し、JST で、QEMU(open_eth)でも同期でき、同期できないときの動きが決まっている
- [REQ-110](../requirements/REQ-110.md) の受け入れ基準: 秘密情報は `.env.local` / CI の secrets から渡り、リポジトリ(と CI の成果物)に入っていないことを確かめる手段がある
- `scripts/run.sh ci` が通る

## 範囲外

- 画面に日時や収集品目を出すこと、通知(phase08)
- 認証情報や設定の保存(NVS など。phase09)
- 画面・スマートフォンからの Wi-Fi の設定(プロビジョニング。M2)
- OTA、クラウド(M2)

## Addendum 2026-12-13: prompt の PR への回答

wurly200a の回答(会話、2026-12-13)。回答の記録を #140 に足す前に、wurly200a が #140 をマージした(2026-12-13)ので、ここに書く。

- 範囲(日時や品目の表示、認証情報の保存、画面・スマートフォンからの Wi-Fi の設定はしない): OK
- wurly200a の環境に 2.4 GHz の Wi-Fi(WPA2 / WPA3 Personal)がある。SSID とパスワードの値はエージェントに伝えず、wurly200a が `.env.local` に書く。
  Step 0 の「実機の Wi-Fi: wurly200a の環境」は、これで分かったので調べない

## Addendum 2026-12-13: Step 0 の承認

wurly200a の回答(会話、2026-12-13)。wurly200a が #141 をマージ(2026-12-13)。

- `docs/results/phase07.md` の「決めてほしいこと」1〜7 をすべて OK:
  1. 時刻の HAL は core(UTC の時刻と、同期済みかどうか)、JST は core で固定の +9 時間
  2. 同期するまでは未同期。ログは `time: synced ... JST` / `time: not synced`。3. 電源断のあとは起動のたびに同期し直す
  4. Wi-Fi の認証情報はビルド時に `.env.local` から `build/` に渡す(CI は認証情報なしでビルド)
  5. 秘密情報の確認は自前の検査を `check` に足す
  6. `sim-test` はコンテナの中の SNTP サーバで同期を確かめる
  7. パーティション表をリポジトリに持ち、アプリの領域を 2 MB にする
- 作業計画は results の表のとおり(Step 1〜6。分割なし)
