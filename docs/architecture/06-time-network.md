---
reqs: [REQ-010, REQ-011, REQ-005, REQ-110, REQ-021, REQ-012, REQ-014]
state: draft
---

# 7. 時刻・ネットワーク

phase07 で作った。今の日時(JST)を 3 ターゲットで得る。画面に出すのは phase08。

## 時刻の HAL と JST

| もの | 中身 |
|---|---|
| `kyou::Clock`(`src/core/include/kyou/clock.hpp`) | 今の時刻(UTC、秒。`std::chrono::sys_seconds`)を返す。同期するまでは `nullopt`(未同期) |
| JST | `kyou::to_jst` が UTC に固定の 9 時間を足し、日付(`year_month_day`)と時刻にする。日本に夏時間はない。ESP-IDF の `TZ` は使わない(ホストのタイムゾーンに左右されず、単体テストで確かめられる) |
| ログ | `kyou-board time: synced 2026-12-13 21:57:33 JST`(最初の同期のとき)、`kyou-board time: not synced`(起動から 30 秒で同期していないとき。その後も同期を続ける) |

| ターゲット | 時刻の取り方 | 実装 |
|---|---|---|
| ホスト | PC の時計(OS が合わせている前提で、いつも同期済み) | `src/host/clock_system.hpp` |
| QEMU | SNTP。サーバはコンテナの中の SNTP サーバ(QEMU から `10.0.2.2`) | `src/firmware/main/net.*` |
| 実機 | SNTP。サーバは `ntp.nict.jp`、`pool.ntp.org` | `src/firmware/main/net.*` |

- SNTP は IP を得てから始める。先に始めると最初の要求が失敗し、再試行(既定 15 秒)まで同期が遅れる(phase07 Step 3 で測った)。同期のあとは ESP-IDF の既定で 1 時間ごとに合わせ直す。
- 電源を切ると時刻は消える(RTC なし)。起動のたびに同期し直し、それまでは未同期として扱う。最後の時刻を保存して使うことはしない(ずれた日付で品目を出すおそれ)。外付けの RTC は M2 で検討する。
- 未同期のときに画面に何を出すかは phase08。

## ネットワーク

アプリからは esp_netif 経由で区別しない(ADR-0005)。

| ターゲット | つなぎ方 | ログ |
|---|---|---|
| QEMU | open_eth(QEMU の `-nic user,model=open_eth`)、DHCP で `10.0.2.15` | `kyou-board net: open_eth (qemu)`、`kyou-board net: got ip 10.0.2.15` |
| 実機 | Wi-Fi の STA(WPA2 / WPA3 Personal)。切れたらすぐにつなぎ直す | `kyou-board net: wifi connecting` / `connected` / `disconnected (reason N), retrying`、`kyou-board net: got ip ...` |
| 実機(設定なし) | アクセスポイントになる(下の「Wi-Fi の初期設定」) | `kyou-board net: scan done, 8 found`、`access point ready`、`phone joined (1)` / `phone left (0)` |

- QEMU かどうかは起動時に分かる(phase05a)。ファームウェアは 1 つで、QEMU と実機で同じ。
- アプリの大きさは Wi-Fi を入れて約 1.12 MB。パーティション表でアプリの領域を 2 MB にした(ADR-0023)。

### 止まったときと戻ったとき(phase11c。[REQ-021](../requirements/REQ-021.md))

- 時刻が一度合えば、通信が切れても時計は進み、ゴミ出しの表示・知らせ・「済み」は動く。
- 時刻のサーバに届かないときは、15 秒から始めて最大 150 秒おきに問い合わせ直す(lwIP の SNTP)。
- go-han は失敗の 1 分後から取り直し、戻れば操作なしで表に戻る。実機で、存在しない接続先に変えて戻すと、約 1 分で取り直した(2026-12-28)。
- 回線は QEMU で切って戻し、操作なしで戻ることを確かめた(2026-12-28)。
- Wi-Fi は、切れるとすぐにつなぎ直す。つなぐ要求そのものが失敗したら `kyou-board net: wifi connect request failed (...)` を出す(長押しのあとの再起動のときにも 1 行出る。害はない)。
- 実機で、スマートフォンのテザリングを設定し、約 11 分(推定。ログの試行の数から)切ってから戻すと、操作なしでつなぎ直し、go-han の取得も戻った。つなぎ直しの間に、異常な再起動はなかった(2026-12-30)。間隔を空ける対策は足していない。

## Wi-Fi の初期設定(phase12a。[REQ-012](../requirements/REQ-012.md)、ADR-0037、ADR-0038)

| 今の状態 | 起きたこと | 次 |
|---|---|---|
| 未設定・失敗(アクセスポイント) | ページで保存した | 確認中として保存し、再起動 |
| 確認中(家の Wi-Fi につなぐ) | IP を得た | 確認済みとして保存し、ふだんの動き |
| 確認中 | 60 秒つながらない | パスワードを消し、理由を残して再起動。失敗へ |
| 確認中 | 電源が切れた | 確認中から始め直す |
| 確認済み | 切れた、起動したときにつながらない | つなぎ直しを続ける |
| 確認済み | − と + の長押し | 設定を消して再起動。未設定へ |

- **アクセスポイント:** 名前は `kyou-` と MAC アドレスの最後の 2 バイト、WPA2、アドレスは `192.168.4.1`。周りの Wi-Fi は、アクセスポイントになる前に 1 回だけ探す(つないだ端末との通信を途切れさせないため)。
- **自動で開くページ:** 名前の問い合わせにはすべて本体のアドレスを返し、知らない場所への要求は `http://192.168.4.1/` に転送する。DHCP でもページのアドレスを知らせる。
- **やり取り:** `GET /api/wifi`(一覧と、前に失敗した名前・理由)、`POST /api/wifi`(名前とパスワード。JSON だけ、1,024 バイトまで。別のサイトからの書き込みは断る)。中身は `kyou/wifi_page.hpp`。
- **受け付けるもの:** WPA2 / WPA3 Personal(2.4 GHz)。パスワードは規格の 8〜63 字の ASCII か、64 桁の 16 進。
- **理由の見分け:** ドライバの切断の理由から選ぶ。認証とハンドシェイクの失敗はパスワード、AP が見つからない(201)は「見つからない」、ほかは前の理由のまま。
- **ログ:** `kyou-board wifi: state unset|trying|confirmed|failed`、`saved from the page`、`confirmed`、`not connected, restarting`。名前とパスワードは出さない。
- 実機(2026-12-30、iPhone、wurly200a): QR コードでつなぎ、ページで設定して、ふだんの画面になった。違うパスワードでは約 1 分で「つながりません」と出て、設定し直せた。電源を入れ直しても設定は残った。正しいパスワードでも、最初の 1 回が reason 202 で失敗し、すぐつながったことがある。iPhone がつながったあと、設定を終える前に一度切れて、つなぎ直しになったことがある(理由は不明)。
- 空きメモリの最小(実機): アクセスポイントの間 162,884 バイト、確認中 197,592 バイト。

## 家のネットワークから開く設定画面(phase12b。[REQ-014](../requirements/REQ-014.md)、ADR-0039、ADR-0040)

- **開き方:** `http://kyou-7f3a.local/`(mDNS。`espressif/mdns`)か、情報の画面に出すアドレス。クラウド経由は予定しない。
- **やり取り:** 中身は `kyou/settings_page.hpp`、`kyou/garbage_page.hpp`、`kyou/settings_file.hpp`。

| 要求 | ログイン | すること |
|---|---|---|
| `GET /` | 要らない | ページを出す。秘密の値は入っていない |
| `POST /api/login` | — | 本体のパスワードを確かめ、Cookie `sid` を渡す |
| `GET /api/settings` | 要る | 機能の並びと、Wi-Fi の名前。Wi-Fi のパスワードは返さない |
| `POST /api/settings` | 要る | 並びを保存し、再起動する |
| `GET /garbage` | 要らない | ゴミの日の設定のページを出す。設定の値は入っていない |
| `GET /api/garbage` | 要る | 表、次の年度の表、知らせる時刻、今日の日付 |
| `POST /api/garbage/check` | 要る | 表を検査し、誤り、注意、1 年の一覧を返す。保存しない |
| `POST /api/garbage` | 要る | 表と時刻を検査して保存し、再起動する |
| `GET /api/export` | 要る | 設定のファイルの中身(ADR-0042)。秘密の値は入らない |
| `POST /api/import` | 要る | ファイルの中身を検査して保存し、再起動する |
| `POST /api/erase` | 要る | すべて消し、再起動する(08 章) |

- **断るもの:** ログインなし(401)、続けて 5 回の間違いのあと 30 秒(429)、別のサイトからの書き込み(403)、JSON でない書き込み(415)、全部を切る設定・誤りのある表・読めないファイル(400)。
- **受け取る大きさ:** ゴミの日の設定と読み込みは 10,240 バイト、ほかは 1,024 バイトまで。JSON の入れ子は 8 段まで(深い JSON で本体が再起動したため。ログインの前の要求も同じ)。
- **接続の数:** Web サーバは同時に 4 つまで。lwIP のソケットは全部で 10 個(`CONFIG_LWIP_MAX_SOCKETS`)で、go-han の取得の分を残す。
- **ログ:** `kyou-board web: settings page ready`、`logged in`、`login locked`、`settings saved (stack free 3820)`、`erase requested`、`restarting`。本体のパスワード、ログインの印、Wi-Fi の名前は出さない。
- 実機(2026-12-31、iPhone と Windows 11 の Chrome、wurly200a): 名前とアドレスで開き、並べ替え、食事の予定を切る、戻す、すべて消す、を行った。保存から、またページが開けるまで 3.7〜8.7 秒(4 回)。
- 空きメモリの最小(実機、go-han の取得を含む): 111,784 バイト。

## 秘密情報(ADR-0024、ADR-0037、[REQ-110](../requirements/REQ-110.md))

- 家の Wi-Fi の SSID とパスワードは、ビルドに使わない。本体で設定し、`wifi_cfg` の領域だけに置く(ADR-0037、08 章)。`.env.local` に前の版の `KYOU_WIFI_*` が残っていても使わず、`build` が使わないことを知らせる。
- ファームウェアは SSID もパスワードもログに出さない(ESP-IDF の Wi-Fi ライブラリの INFO のログも止める)。本体のパスワードも出さない。
- CI は認証情報なしでビルドする(CI の `firmware` の成果物と Release の zip に入らない)。CI に `KYOU_WIFI_*`・`GOHAN_URL`・`DEVICE_TOKEN` があれば `build` と `secret-scan` が失敗する。
- go-han の接続先とトークン([REQ-010](../requirements/REQ-010.md))は、ビルド時に渡す: `.env.local` の `GOHAN_URL` / `DEVICE_TOKEN` から `build/secrets/gohan_credentials.h` を作ってファームウェアに入れる(値はコンテナのコマンドライン・環境変数・ログに出さない)。両方なければ無効。片方だけのとき、`https://` で始まらないときは、ビルドを失敗させる(本体は http を使わない)。
- `scripts/run.sh secret-scan`: `.env.local` が git に無視されていること、`.env.local` の値(Wi-Fi、go-han の接続先・そのホスト名・トークン)が、追跡中のファイル・これから足すファイル・全ブランチの履歴にないことを確かめる(値は表示しない)。

## 未確定

- 未同期のときの画面の表示 — phase08

## go-han の予定(phase11b。[REQ-010](../requirements/REQ-010.md)、[REQ-011](../requirements/REQ-011.md))

go-han は、家族の食事の予定を入れる別のシステム。同じ形で答えるサーバなら、go-han でなくてもよい。画面と知らせは 05 章。

- 要求: `GET <接続先>/api/meals?date=2026-12-27&days=3`、ヘッダ `Authorization: Bearer <トークン>`
- 応答: 日付をキーにした JSON のオブジェクト。値は、その日の人ごとの予定の配列(例は架空)

  ```json
  {"2026-12-27": [{"user_id": 1, "user_name": "父", "lunch": 0, "dinner": 1,
                   "defaultLunch": 3, "defaultDinner": 2}],
   "2026-12-28": [], "2026-12-29": []}
  ```

| 項目 | 意味 |
|---|---|
| `user_id` | 1 以上の整数。前の予定と比べるときは、名前ではなくこれを使う |
| `user_name` | 画面に出す名前 |
| `lunch`、`dinner` | 1 = なし、2 = 家、3 = 弁当、0 = 指定なし(下の既定を使う) |
| `defaultLunch`、`defaultDinner` | その曜日の既定。値は同じ |

- 取得は専用のタスク(`src/firmware/main/gohan.cpp`)。時刻が合ってから始め、5 分ごと、失敗したら 1 分後、日付が変わったらすぐに取る。転送(3xx)は追わない(トークンをほかの相手に送らない)。
- 実機の接続先は `https://` だけ。証明書は ESP-IDF の一式で検証し、期限も確かめる(`CONFIG_MBEDTLS_HAVE_TIME_DATE`)。接続先がなければタスクを作らない。
- QEMU の接続先は、コンテナの中の模擬サーバ(`scripts/lib/gohan_mock.py`、`http://10.0.2.2:8080`)に固定で、`.env.local` の値を使わない。`sim` と `sim-test` が模擬サーバを動かす。ホストは、`KYOU_GOHAN_MOCK=1 scripts/run.sh run-host` のときだけ模擬サーバから取る(http だけの小さいクライアント `src/host/gohan_http.hpp`)。
- 実機(2026-12-27、wurly200a の自宅の go-han): 21:20〜22:43 の 17 回がすべて成功。1 回 6.9〜7.6 秒、内蔵メモリの空きの最小は 133,184 バイトで、PSRAM は使っていない。タスクのスタックの残りは 4,408 バイト。
- ログ: `kyou-board gohan: on` / `off`、`fetched in 812 ms (heap min 180000)`、`failed (denied)`(401・403)、`failed (http 503)`、`failed (no connection)`。接続先・トークン・名前・予定は出さない。失敗したときに接続先の名前を出すライブラリ(`esp-tls` など)のログは止める。
- 解析・比較は core の `kyou::meals`(`kyou/meals.hpp`)。JSON は ESP-IDF に入っている cJSON で読む(ホストのテストも同じソース)。先頭の日がない応答は、失敗として扱う。17 人目からは読まない。
- 変更を知らせるのは、今日(昼は 13:00、夕は 20:00 まで)と明日。前に確認した予定と比べ、初めて見る日・人、過ぎた食事は、知らせずに受け入れる。確認する前に元に戻った変更は消える。
- テスト: `Req010_Meals.*`、`Req011_Review.*`、`Req011_Saved.*`(`src/host/tests/test_meals.cpp`)、`Req010_Board.*`、`Req011_Board.*`(`test_meals_board.cpp`)。
