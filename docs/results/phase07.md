# Phase 07 結果: 時刻とネットワーク

- 期間: 2026-12-13 〜 2026-12-13
- prompt: `docs/prompts/phase07.md`(Addendum の有無: あり。prompt の PR への回答、Step 0 の承認)

## Step 0 の結果

### 調査 1: QEMU の open_eth で DHCP と NTP が通るか(測った)

`scripts/run.sh probe-net-qemu`(`scripts/tasks/probe-net-qemu.sh`、`scripts/probe/net-qemu/`)で、試し用のファームウェア(open_eth で DHCP → SNTP)を QEMU(`-nic user,model=open_eth`)で動かした。ビルダーのコンテナの中、手元の PC(2026-12-13)。

| 項目 | 結果 |
|---|---|
| 設定 | `CONFIG_ETH_USE_OPENETH=y` と、`esp_eth_mac_new_openeth` + `esp_eth_phy_new_dp83848`(ESP-IDF の `protocol_examples_common` と同じ形)。QEMU は `-nic user,model=open_eth` を足すだけ |
| DHCP | 毎回 `10.0.2.15` を得た(起動から 1.7〜1.9 秒) |
| 外の NTP(`pool.ntp.org`) | 4 回のうち 1 回はタイムアウト(20 秒)、3 回は 0.2〜4.7 秒で同期 |
| 外の NTP(`ntp.nict.jp`) | 3 回とも 0.5〜1.7 秒で同期 |
| コンテナの中の SNTP サーバ(QEMU から `10.0.2.2`) | 2 回とも同期(1.8 秒、2.6 秒)。サーバは Python の 30 行ほどの試し(`scripts/probe/net-qemu/sntp_server.py`)。一般のユーザーのまま UDP 123 を開けるため、コンテナに `--sysctl net.ipv4.ip_unprivileged_port_start=0` を付けた |
| JST | ESP-IDF で `TZ=JST-9` にして `localtime_r` すると、UTC に 9 時間を足した時刻になった(`2026-12-13 11:21:40` → `20:21:40 JST`)。同期した時刻はコンテナの時計と秒まで一致 |

- `pool.ntp.org` のタイムアウトは、PC から直接問い合わせたときにも 1 回起きた(引くたびに別のサーバになる)。QEMU のネットワークの問題ではない(推定)。
- **GitHub Actions の CI では測っていない**(不明)。外の NTP に頼らない形(決めること 6)にすれば、CI に要るのは `--sysctl` が付けられることだけになる。これは Step 3 の PR の CI で確かめる。

### 調査 2: Wi-Fi と open_eth を入れたときのサイズ(測った)

同じ試し用のファームウェアで、ネットワークを使わないもの(基準)と、Wi-Fi・open_eth・SNTP をリンクしたもの(Wi-Fi は実行しないが、リンクに残す)を比べた。ESP-IDF の既定の最適化(`-Og`)。

| ファームウェア | アプリのサイズ |
|---|---|
| 試し: ネットワークなし | 162,128 バイト |
| 試し: Wi-Fi + open_eth + SNTP | 815,104 バイト(+652,976) |
| 今の kyou-board(LVGL・OLED・入力) | 503,280 バイト |
| 今の kyou-board + ネットワーク(推定) | 約 1,156,000 バイト |

- 今のパーティション表は ESP-IDF の既定の single app(`factory` のアプリの領域は 1 MB = 1,048,576 バイト)。**ネットワークを足すと 1 MB を超える見込み**(推定。足し算なので、共通の部分の分だけ実際は少し小さい)。
- フラッシュは 4 MB(`sdkconfig.defaults`)なので、パーティション表を自分で持てば足りる(決めること 7)。

### 決めること 1: 時刻の HAL と JST

推奨:

- core に時刻の HAL のインターフェースを置く: 「今の時刻(UTC の `std::chrono::sys_seconds`)と、同期済みかどうか」を返す。テストでは差し替える(偽の時計)。
- JST への変換は core で、UTC に 9 時間を足して `year_month_day` と時・分にする。日本に夏時間はないので固定の差で足りる。
  ESP-IDF の `TZ` は使わない(ホストのコンテナのタイムゾーンにも左右されず、単体テストで確かめられる)。
- 実装: ホスト = PC の時計(`system_clock`。いつも同期済みとみなす。PC の時計は OS が合わせている前提)、QEMU と実機 = SNTP で同期するまでは「未同期」。
- 選択肢: (a) 上の推奨、(b) ESP-IDF の `TZ=JST-9` と `localtime_r`(調査 1 で動くことは確かめた。ホストは別の方法が要る)。推奨は (a)。

### 決めること 2: 同期するまで・同期できないときの動き

推奨:

- 同期するまでは、時刻の HAL が「未同期」を返す。phase08 の表示は「未同期」を受け取って、日付の代わりにその旨を出す(何を出すかは phase08)。
- ログ: ネットワーク(`kyou-board net: got ip 10.0.2.15`)、同期(`kyou-board time: synced 2026-12-13 20:21:40 JST`)、起動から一定時間(例: 30 秒)同期できなければ `kyou-board time: not synced`(その後も SNTP は続ける)。
- 再試行と再同期は ESP-IDF の SNTP に任せる(同期のあとも定期的に合わせ直す。既定は 1 時間ごと)。値を変える必要があるかは、測ってから決める(今は根拠がないので変えない)。

### 決めること 3: 電源断のあとの時刻(RTC なし)

推奨: 起動のたびに NTP で同期し直す。同期するまでは未同期として扱う(決めること 2)。最後の時刻を保存して使う案は、ずれた日付で品目を出すおそれがあるので取らない。
外付けの RTC は M2(製品化)で検討する。[REQ-005](../requirements/REQ-005.md) の未確定事項にこの結論を書く。

### 決めること 4: Wi-Fi の認証情報をファームウェアに渡す方法

| 案 | 中身 | 長所 | 短所 |
|---|---|---|---|
| (a) 推奨 | ビルド時: `.env.local` の `KYOU_WIFI_SSID` と `KYOU_WIFI_PASSWORD` を、`scripts/run.sh build` がビルドのディレクトリ(`build/firmware/`、git 管理外)のファイルに書き、ファームウェアに入れる | 保存の仕組み(phase09)が要らない。CI は値を持たないので、CI の成果物には入らない | 値を変えたらビルドし直す。手元のファームウェアのファイル(`build/` の下)には値が入る |
| (b) | 実行時: UART のコマンドで渡し、NVS に保存する | ビルドし直さずに変えられる | 保存(phase09)が要る。シリアルのログ(`captures/`)にパスワードが残るおそれ |
| (c) | `sdkconfig` の値(menuconfig) | ESP-IDF の普通のやり方 | `sdkconfig` は生成物だが、`sdkconfig.defaults` に書くと事故でコミットしやすい |

- 認証情報がないとき(CI、`.env.local` に書いていない人)は、Wi-Fi を使わずに動く(実機ではログに `kyou-board net: no wifi credentials`)。
- ファームウェアは SSID もパスワードもログに出さない。

### 決めること 5: 秘密情報が入っていないことを確かめる手段

推奨: 自前の検査(依存なし)を `scripts/run.sh check` に足す。

- `.env.local` に値があれば、その値そのものが、追跡中のファイルと、git の履歴(`git log -p -S`)に入っていないかを調べる(値は表示しない)。
- `.env.local` が `.gitignore` に当たっていることを確かめる(`git check-ignore`)。
- CI のビルドは認証情報なしで行い、そのことをビルドのログの行(例: `wifi credentials: none`)で確かめる(CI の成果物に値が入っていない根拠)。
- 選択肢: (b) gitleaks などの道具(コンテナのイメージを足す。依存の追加)。パスワードの形をした文字列を広く探せるが、このプロジェクトの秘密は Wi-Fi の値だけなので、値そのものを探す (a) で足りる。推奨は (a)。

### 決めること 6: QEMU のテスト(`sim-test`)で同期を確かめるか

推奨: 確かめる。外の NTP には頼らず、コンテナの中で SNTP サーバ(調査 1 の試しを整えたもの)を動かし、QEMU のファームウェアは `10.0.2.2` に問い合わせる。

- QEMU のときのサーバは `10.0.2.2` だけにする(実機は `ntp.nict.jp` と `pool.ntp.org`)。QEMU かどうかは起動時に分かる(phase05a)。
- `scripts/run.sh sim`(人が見る用)も同じく SNTP サーバを動かす。
- 理由: CI の結果が外のネットワーク(調査 1 で `pool.ntp.org` が 1 回タイムアウト)に左右されない。同期した時刻はコンテナの時計なので、`sim-test` は「同期した」ことと、JST の形だけを確かめる。
- 画面のスナップショットは時刻を出さないので変わらない(表示は phase08)。

### 決めること 7: パーティション表

推奨: パーティション表をリポジトリに持ち(`src/firmware/partitions.csv`)、アプリの領域を 2 MB にする。

| 名前 | 種類 | 大きさ |
|---|---|---|
| nvs | data / nvs | 24 KB(既定と同じ。Wi-Fi が使う) |
| phy_init | data / phy | 4 KB(既定と同じ) |
| factory | app | 2 MB |
| (残り 約 1.9 MB) | — | phase09 の保存(LittleFS など)と M2 の OTA のために空けておく |

- 実機は、パーティション表が変わるので、次の書き込みで全体を書き直す(`scripts/run.sh flash` はブートローダ・パーティション表・アプリを書くので、手順は今のまま。推定。Step 2 で確かめる)。
- 選択肢: (b) アプリの領域を 4 MB 近くまで広げる(phase09 で表を作り直すことになる)、(c) ESP-IDF の既定の「single app large」(1.5 MB)。推奨は (a) 2 MB(phase09・M2 で使う領域を残し、当面のアプリの伸びも入る)。

### 作業計画

| Step | 内容 | マージ条件 | 依存 |
|---|---|---|---|
| 1 | core: 時刻の HAL のインターフェース、JST への変換、ログの行。ホストの実装(PC の時計)と、起動ログに日時を 1 行。単体テスト | 動作変更(ホストの起動ログに 1 行) | — |
| 2 | パーティション表(アプリ 2 MB)。ADR | 機械的変更(動きは変えない。`sim-test` が同じに通る) | — |
| 3 | ファームウェア: esp_netif、QEMU では open_eth、SNTP(QEMU は `10.0.2.2`、実機は外のサーバ)、時刻の HAL の実装とログ。QEMU に NIC と SNTP サーバ、`sim-test` で同期を確かめる | 動作変更 | 1, 2 |
| 4 | Wi-Fi と認証情報: `.env.local` からビルド時に渡す(なければ Wi-Fi を使わない)、`check` の秘密情報の検査、CI のビルドが認証情報なしであることの確認。ADR | 追加のみ(認証情報がなければ動きは変わらない) | 3 |
| 5(承認) | wurly200a が `.env.local` に認証情報を書いて実機に書き込み、Wi-Fi につないで同期することを確かめる | 文書のみ(確認の記録) | 4 |
| 6 | 設計書(06・03・08 章)、ガイド(認証情報の設定、同期の確かめ方)、[REQ-005](../requirements/REQ-005.md)・[REQ-110](../requirements/REQ-110.md) を verified | 文書のみ | 5 |

- Step 1 と 2 は互いに依存しないので、並べて出せる。3 以降は前の PR のマージ後に main から切る。
- Step は 6 つで、上限(6 を超えたら分割)に収まる。別々に使える成果物も 1 つ(時刻を得ること)なので、分割しない。
  分けるなら 07a(Step 1〜3: 時刻の HAL、QEMU の NTP)と 07b(Step 4〜6: Wi-Fi と秘密情報)。

### 決めてほしいこと

1. 時刻の HAL と JST を core の固定の +9 時間で扱う(決めること 1 の (a))でよいですか?
2. 未同期のときの動き(決めること 2)と、電源断のあとは起動のたびに同期し直す(決めること 3)でよいですか?
3. Wi-Fi の認証情報はビルド時に `.env.local` から渡す(決めること 4 の (a))でよいですか?
4. 秘密情報の確認は自前の検査を `check` に足す(決めること 5 の (a))でよいですか?
5. `sim-test` はコンテナの中の SNTP サーバで同期を確かめる(決めること 6)でよいですか?
6. パーティション表をリポジトリに持ち、アプリの領域を 2 MB にする(決めること 7 の (a))でよいですか?
7. 分割せずに 6 Step で進めてよいですか?

## 要約

3 ターゲットで今の日時(JST)を得られるようになった。実機は Wi-Fi、QEMU は open_eth でつなぎ、NTP で同期する(ホストは PC の時計)。時刻の HAL(`kyou::Clock`)と JST の変換は core にあり、未同期を扱う。
Wi-Fi の認証情報は `.env.local` からビルド時に渡し、リポジトリと CI の成果物に入らないことを `secret-scan` で確かめる。ネットワークでアプリが 1 MB を超えるので、パーティション表を持ってアプリの領域を 2 MB にした。

## PR

| Step | PR | マージ条件 |
|---|---|---|
| prompt | #140 | 文書のみ |
| Step 0 | #141 | 文書のみ |
| Step 1(時刻の HAL、JST、ホストの時計) | #142 | 動作変更(ホストの起動ログに 1 行) |
| Step 2(パーティション表、ADR-0023) | #143 | 機械的変更 |
| Step 3(QEMU の open_eth と NTP、sim-test) | #144 | 動作変更 |
| Step 4(Wi-Fi と認証情報、secret-scan、ADR-0024) | #145 | 追加のみ(認証情報がなければ Wi-Fi のコードも入らない) |
| Step 5・6(実機の確認の記録、設計書、ガイド、REQ) | #146 | 文書のみ |

すべて wurly200a がマージ(2026-12-13)。Step 1 と 2 は main から並べて出し、ほかは前の PR のマージ後に main から切った(積んでいない)。Step 5 と 6 はどちらも文書だけなので 1 つの PR にした(phase05b の #131 と同じ)。

## REQ 達成状況

| REQ | 結果状態 | 根拠 |
|---|---|---|
| [REQ-005](../requirements/REQ-005.md) | verified | NTP で同期: 実機(Wi-Fi、`ntp.nict.jp` / `pool.ntp.org`)で `kyou-board time: synced 2026-12-13 21:57:33 JST`(下の証拠)。JST: `Req005_Jst.*`、`Req005_TimeMessage.Format`。QEMU(open_eth): `sim-test`(手元と CI)。未同期の動き: `Req005_Clock.*`、30 秒で `time: not synced`(`captures/phase07-not-synced/qemu.log`) |
| [REQ-110](../requirements/REQ-110.md) | verified | `.env.local` からビルド時に渡す(ADR-0024)。CI は認証情報なしでビルドし、CI の secrets は使わない。`secret-scan` が仕込んだ値を追跡中のファイルと履歴で見つけた(#145)。実機のログに SSID もパスワードもない(Step 5 の 2 回目) |

## 判断と理由

- 時刻の HAL は core(UTC の `sys_seconds` と、同期済みかどうか)、JST は core で固定の +9 時間(wurly200a の同意、会話、2026-12-13。Step 0 の決めること 1)
- 未同期を扱い、電源断のあとは起動のたびに同期し直す。RTC は M2 で検討(決めること 2・3)
- QEMU は外の NTP に頼らず、コンテナの中の SNTP サーバ(`scripts/lib/sntp_server.py`)で同期する。CI でも `--sysctl` が効いた(#144。Step 0 では測っていなかった)
- SNTP は IP を得てから始める(先に始めると再試行まで遅れ、`sim-test` が時間切れになった。#144 で測った)
- パーティション表を持ち、アプリの領域を 2 MB にした(ADR-0023)。Wi-Fi を入れたアプリは 1.12 MB で、既定の 1 MB には入らなかった
- `sdkconfig.defaults` を変えても手元の古い `sdkconfig` が勝つので、`build` で作り直すようにした(#143 で気づいた)
- Wi-Fi の認証情報はビルド時に `.env.local` から(ADR-0024)。ESP-IDF の Wi-Fi ライブラリが INFO のログに SSID を出すので、タグ `wifi` を警告以上にした(Step 5 の実機で気づき、#145 の中で直した)

- 秘密情報の検査を、Step 0 の案の「`scripts/run.sh check` に足す」ではなく、プロジェクトのタスク `scripts/run.sh secret-scan` にした(Step 4、ADR-0024)。
  `check` はハーネスの検査で、プロジェクトから足せるのは必須ファイルの一覧(`.harness/required-files`)だけ。`check` を変えるのはハーネスの変更(`docs/workflow.md` §7)になるので、`erc` などと同じく `ci.sh` の steps と CI の `check` のジョブに並べた

## 設計書・文書の更新

- 更新: `docs/architecture/06-time-network.md`(書き直し)、`03-software.md`(時刻の HAL、ディレクトリ)、`08-build-test-ci.md`(`secret-scan`、`build`、SNTP サーバを使う `sim` / `sim-test`)、`09-decisions.md`(ADR-0023、0024)、[REQ-005](../requirements/REQ-005.md)、[REQ-110](../requirements/REQ-110.md)
- 未反映: なし

## 成果物の更新

- 更新: 組み立て・試し方のガイド(`docs/guide/flash-and-try.md`: Wi-Fi の設定、`secret-scan`、時刻の確かめ方。#146)、設計書 PDF(7 章ほか。Release は `m1`)、ファームウェア(Wi-Fi と NTP。CI の成果物は認証情報なし)、README の先頭(今できることに Wi-Fi と時刻。この close)
- 変更なし: 回路図(配線は変えていない)

## 新規提案 REQ

- なし

## 証拠

- Step 5(実機の Wi-Fi と NTP。wurly200a が `.env.local` に認証情報を書き、`secret-scan` と `build` を実行。書き込みとモニタは wurly200a の承認でエージェントが実行。会話、2026-12-13):
  - 1 回目(#145 のマージ前のブランチ): `wifi connecting` → `wifi connected` → `got ip`(家の LAN のアドレス)→ `kyou-board time: synced 2026-12-13 21:54:43 JST`(2 秒後の PC の時計は 21:54:45 JST)。
    ただし ESP-IDF の Wi-Fi ライブラリが INFO のログに SSID とルータの MAC アドレスを出していた。#145 の中で、タグ `wifi` を警告以上に絞った(ADR-0024)
  - 2 回目(修正後): 同じ流れで `kyou-board time: synced 2026-12-13 21:57:33 JST`(2 秒後の PC の時計は 21:57:35 JST)。monitor・flash・build のログに SSID もパスワードもないことを、`.env.local` の値で検索して確かめた(値は表示していない)
  - `captures/phase07-wifi/2026-12-13-monitor.log`(SSID は伏せ字にした)、`2026-12-13-monitor-2.log`(git 管理外)
- QEMU: `scripts/run.sh sim-test`(手元と CI)。SNTP サーバなしで動かすと 30 秒で `kyou-board time: not synced`(`captures/phase07-not-synced/qemu.log`)

- `captures/probe-net-qemu/`: QEMU のログ(`qemu-*.log`)、ビルドのログ、SNTP サーバのログ(git 管理外)
- 出し直しに使うスクリプト: `scripts/tasks/probe-net-qemu.sh`、`scripts/probe/net-qemu/`

## 問題・学び

- 測ってから決めたことが効いた: サイズ(Step 0 の調査 2)でパーティション表の変更を先に出せ、Step 4 の Wi-Fi で 1 MB を超えても困らなかった
- 実機で初めて分かったこと(ライブラリのログの SSID)があった。秘密情報を扱う Step は、実機のログを値で検索して確かめるとよい(今回はそうした)
- #140 が、回答を記録するコミットを push する前にマージされた。push で消えたブランチを作り直してしまい、消し直した(回答は Step 0 の PR の Addendum に書いた)。push の前に PR がマージされていないかを見るとよい
- herdr のバックエンドでは、コマンドラインで渡した環境変数がペインに届かない(`RUN_PASS_ENV` に書いたものだけ)。秘密の値を `RUN_PASS_ENV` で渡すとペインに打ち込まれるので、試しはバックエンドを direct にした

### ハーネスの観点

- PR: 7 本(最大の差分 326 行 = #141、積んだ段数の最大 0)
- マージ待ちで止まった回数: 7 回(どれも短い)
- 承認ゲート以外で人の介入が必要だった場面: Step 5 で、書き込みとモニタの実行の承認(2 回。2 回目は修正の確認)
- 手順書どおりにいかなかった箇所: prompt の PR が、回答の記録の前にマージされた(上の「問題・学び」)。Addendum で記録したので手順の範囲で済んだ
- ハーネスに反映したこと: なし
- 反映しなかった改善候補: 「push の前に PR の状態を見る」は open-pr.md の手順 8(マージされたと分かったら)の裏返しで、エージェントの注意で足りるので足さない。秘密情報の検査は、Wi-Fi の値だけを探すプロジェクトのタスクなので、ハーネスには移さない

## 次フェーズへの申し送り

- phase08(表示・通知・「済み」): 時刻の HAL(`kyou::Clock`。ホストは `SystemClock`、ファームウェアは `kyou::fw::clock()`)から `to_jst` で今日の日付を得て、収集ルール(`kyou::collection`、U-24)に渡す。未同期(`nullopt`)のときの表示を決める
- Wi-Fi が切れたときは、待たずにつなぎ直している。間隔を空ける必要があるかは、長く動かして測ってから決める
- 認証情報や設定の保存、画面からの Wi-Fi の設定は phase09・M2
