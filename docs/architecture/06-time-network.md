---
reqs: [REQ-010, REQ-011, REQ-005, REQ-110, REQ-021]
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
| 実機(認証情報なし) | つながない | `kyou-board net: no wifi credentials` |

- QEMU かどうかは起動時に分かる(phase05a)。ファームウェアは 1 つで、QEMU と実機で同じ。
- アプリの大きさは Wi-Fi を入れて約 1.12 MB。パーティション表でアプリの領域を 2 MB にした(ADR-0023)。

### 止まったときと戻ったとき(phase11c。[REQ-021](../requirements/REQ-021.md))

- 時刻が一度合えば、通信が切れても時計は進み、ゴミ出しの表示・知らせ・「済み」は動く。
- 時刻のサーバに届かないときは、15 秒から始めて最大 150 秒おきに問い合わせ直す(lwIP の SNTP)。
- go-han は失敗の 1 分後から取り直し、戻れば操作なしで表に戻る。実機で、存在しない接続先に変えて戻すと、約 1 分で取り直した(2026-12-28)。
- 回線は QEMU で切って戻し、操作なしで戻ることを確かめた(2026-12-28)。
- Wi-Fi は、切れるとすぐにつなぎ直す。つなぐ要求そのものが失敗したら `kyou-board net: wifi connect request failed (...)` を出す。**長く切れてから戻る動きは、実機でまだ確かめていない**(phase12 で、別の SSID を設定し、その SSID を消して戻す形で確かめる)。

## 秘密情報(ADR-0024、[REQ-110](../requirements/REQ-110.md))

- Wi-Fi の SSID とパスワードは `.env.local`(git 管理外)の `KYOU_WIFI_SSID` / `KYOU_WIFI_PASSWORD`。`scripts/run.sh build` が `build/secrets/wifi_credentials.h` を作ってファームウェアに入れる。値はコンテナのコマンドライン・環境変数・ログに出さない。
- ファームウェアは SSID もパスワードもログに出さない(ESP-IDF の Wi-Fi ライブラリの INFO のログも止める)。Wi-Fi の設定は RAM に置き、NVS に書かない。
- CI は認証情報なしでビルドする(CI の `firmware` の成果物と Release の zip に入らない)。CI に `KYOU_WIFI_*`・`GOHAN_URL`・`DEVICE_TOKEN` があれば `build` と `secret-scan` が失敗する。
- go-han の接続先とトークン([REQ-010](../requirements/REQ-010.md))も同じ渡し方: `.env.local` の `GOHAN_URL` / `DEVICE_TOKEN` から `build/secrets/gohan_credentials.h` を作る。両方なければ無効。片方だけのとき、`https://` で始まらないときは、ビルドを失敗させる(本体は http を使わない)。
- `scripts/run.sh secret-scan`: `.env.local` が git に無視されていること、`.env.local` の値(Wi-Fi、go-han の接続先・そのホスト名・トークン)が、追跡中のファイル・これから足すファイル・全ブランチの履歴にないことを確かめる(値は表示しない)。

## 未確定

- 未同期のときの画面の表示 — phase08
- Wi-Fi の設定を画面やスマートフォンから変えること(プロビジョニング)、認証情報の保存 — M3 で作る(本体のアクセスポイントと、家のネットワークから開く設定画面。[REQ-012](../requirements/REQ-012.md)、[REQ-014](../requirements/REQ-014.md))。クラウド経由は予定しない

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
