---
reqs: [REQ-101, REQ-102, REQ-004, REQ-020, REQ-021, REQ-012, REQ-013, REQ-008, REQ-014, REQ-015, REQ-018, REQ-023]
state: draft
---

# 4. ソフトウェア構成

## 層

| 層 | 責務 | ハードウェア依存 |
|---|---|---|
| アプリ層 | 画面遷移、通知の判断、「済み」操作 | なし |
| サービス層 | 収集ルールとスケジューラ(下の節)、時刻、設定 | なし |
| HAL | 表示、入力、LED、時刻源、ネットワーク、保存 | インターフェースのみ |
| ターゲット実装 | HAL の実装(ホスト / QEMU / 実機) | あり |

- アプリ層・サービス層はホストの単体テスト(GoogleTest, ADR-0007)で検証する。
- HAL のインターフェースは phase03〜09 で順に定義する。表示は phase03 で定義した(`kyou::ui::DisplaySink`。06 章、ADR-0013)。入力のイベント(`kyou::ButtonEvent`)と LED(`kyou::Led`)は phase05a で core に定義した(06 章)。時刻(`kyou::Clock`)は phase07 で core に定義した(07 章)。保存(`kyou::Storage`)は phase09 で core に定義した(08 章)。

## ディレクトリ構成(phase01a で決定、phase03 で ui/ を追加、ソースを src/ の下に移動)

| 場所 | 中身 |
|---|---|
| `VERSION` | 版(1 行)。ホストは CMake の project VERSION、ファームウェアは PROJECT_VER に読み込む |
| `src/` | プロジェクトのソース(docs/workflow.md §5「ディレクトリの置き方」) |
| `src/core/` | ハードウェアに依存しない C++(C++20。ADR-0021)。`CMakeLists.txt` で `ESP_PLATFORM` を見て、ESP-IDF のコンポーネント(`idf_component_register`)と普通のライブラリ(`kyou_core`)を切り替える |
| `src/core/include/kyou/` | 公開ヘッダ(起動ログ、入力のイベント、LED の HAL、時刻の HAL と JST、収集ルール、リマインダーの中身 `reminder.hpp`、アプリのループの中身 `app.hpp`、保存の HAL `storage.hpp` と「済み」の形 `saved_state.hpp`、Wi-Fi の設定 `wifi_setup.hpp` など。下の節) |
| `src/host/sample_area.rules` | 架空の地域の表。テスト、画面の画像、PC 版、`sim-test` で使う。ファームウェアには入れない |
| `src/ui/fonts/` | 画面のフォント(生成物 `kyou_font_12.c` と字の一覧。ADR-0025、ADR-0033) |
| `src/ui/` | 画面(LVGL 9.6.0)と表示の HAL(`DisplaySink`)。core と同じく ESP-IDF のコンポーネント / 普通のライブラリ(`kyou_ui`) |
| `src/ui/lv_conf.h` | LVGL の設定(ホストとファームウェアで共有) |
| `src/ui/idf_component.yml` | ファームウェアの依存(LVGL、`esp_lcd_qemu_rgb`)。ホストは `CMakeLists.txt` の FetchContent(同じ版) |
| `src/firmware/` | ESP-IDF のプロジェクト(ESP32)。`EXTRA_COMPONENT_DIRS` で `../core` と `../ui` を取り込む |
| `src/firmware/main/` | `app_main`、表示の実装(QEMU の仮想パネル、実機の OLED)、入力のタスク、ネットワークと時刻(`net.*`。07 章)、保存(`storage_nvs.*`。08 章)、初期設定(`setup_*`、`pages/wifi.html`。下の節)、設定画面(`home_web.*`、`pages/home.html`、ゴミの日の `pages/garbage.html`。下の節)、2 つのページの共通の部分(`web_util.*`) |
| `src/firmware/partitions.csv` | パーティション表(アプリ 2 MB。ADR-0023。Wi-Fi の設定の領域 16 KB。ADR-0037) |
| `src/firmware/sdkconfig.defaults` | 設定の正(`sdkconfig` は `build/firmware/` に生成し、コミットしない) |
| `src/firmware/dependencies.lock` | component manager の版の固定(`managed_components/` はコミットしない) |
| `src/host/` | ホスト(Linux)用の CMake のプロジェクト。`add_subdirectory` で `../core`、`../ui` を取り込む |
| `src/host/main.cpp` | 実行ファイル `kyou-host`(SDL のウィンドウ) |
| `src/host/snapshot.cpp`、`png.*` | 画面スナップショット `kyou-snapshot` |
| `src/host/display_*` | 表示の実装(メモリ、SDL) |
| `src/host/storage_file.hpp` | 保存の実装(ファイル) |
| `src/host/tests/` | 単体テスト `host_tests`(GoogleTest) |
| `docker/builder-host/` | ホスト用のビルダー(ビルダー + `libsdl2-dev`。ADR-0014) |
| `build/host/`、`build/firmware/` | 出力(git 管理外) |
| `build/secrets/` | go-han の接続先とトークンのヘッダ(`.env.local` から `build` が作る。git 管理外。ADR-0024、ADR-0034)。Wi-Fi の値は入らない(ADR-0037) |

- QEMU と実機は**同じファームウェア**を使う。起動ログのターゲット名はチップ名(`target=esp32`)で、
  QEMU かどうかはファームウェアではなく実行側(タスク)が区別する。
- 起動ログの形は `kyou::hello_message()` が決める(例: `kyou-board hello target=host version=0.1.0`)。スモークテストはこの行で判定する。

## 収集ルールとスケジューラ(phase06。[REQ-004](../requirements/REQ-004.md))

サービス層の最初の部品。core の `kyou/collection.hpp`(名前空間 `kyou::collection`)にあり、ハードウェアにも時刻の取得にも依存しない。今日の日付は呼ぶ側が渡す(取得は phase07)。

| もの | 中身 |
|---|---|
| 日付 | `std::chrono::year_month_day`(C++20 の暦。タイムゾーンは扱わない。ADR-0021) |
| 品目 | 記号(例: `K`)と名前(UTF-8。例: `可燃ごみ`)。データに書いた順で返す |
| ルール | 毎週(曜日の集合)/ 第 n 曜日(曜日の集合 × n = 1〜5 の集合)/ 基準日から n 週ごと(基準日より前にも続き、休みの日も数える) |
| 条件と期間 | ルールごとに、特定の月だけ(`months=`)、始まりと終わり(`from=`、`until=`)。表の期間(`period`) |
| 例外 | 日付ごとの取り消し(品目を書かなければ全品目)と追加。祝日の表は持たない(ADR-0022) |
| `items_on(schedule, date)` | その日の品目の記号の一覧。ルールに当たる品目から取り消しを除き、追加を足す |
| `next_collection(schedule, item, from, max_days)` | `from`(その日を含む)以降で、その品目が収集される最初の日(既定で 366 日先まで) |
| `parse_schedule(text)` | ルールのテキストを読む。誤りは行番号と理由をすべて返し、誤りがあればデータを使わない |

- ルールのデータは 1 行 1 ルールのテキスト(書式は `src/core/src/collection_parse.cpp` の先頭と ADR-0022、ADR-0041)。使う人が設定のページで入れたものを、本体に保存する(07 章)。出荷時は空で、画面に「ゴミの日が未設定」と出る。
- 例(`src/host/sample_area.rules` の抜粋。架空の地域):

  ```
  item K 可燃ごみ
  K weekly mon fri
  E nth 1 3 thu
  skip 2026-12-31
  ```

- テスト: ホストの単体テスト `Req004_*`(`src/host/tests/test_collection.cpp`、`test_collection_parse.cpp`)。架空の地域の表を読んで、年末年始の品目と次の収集日も確かめる。
- 画面と通知につなぐのはアプリ層(下の節)。表は起動時に保存先から読む(`kyou/garbage_settings.hpp`)。

## アプリのループとタスク(phase08a、08b)

ループの中身は core の `kyou::App`(`kyou/app.hpp`)にあり、ホストとファームウェアで同じ。次の 2 つを呼ぶ側に提供する。

| 関数 | 中身 |
|---|---|
| `update(今の時刻)` | 250 ms ごとに呼ぶ。画面の中身(`kyou::Screen`)を作り、変わったときだけ返す(呼ぶ側が描く)。LED の点滅を進める |
| `on_event(ボタンのイベント, 今の時刻)` | Enter の押下を、先頭の知らせを出した機能(なければ今の画面の機能)に渡し、ログの行を返す。呼ぶ側はこのあとすぐ `update` を呼んで描き直す |

画面と知らせを持つ機能は `kyou::Feature`(`kyou/notice.hpp`)を実装する(phase11a)。今はゴミ出しの `kyou::reminder::Garbage`、食事の予定の `kyou::meals::Board`、情報の画面の `kyou::info::Board`。

- `App` は毎回、各機能に「今出すべき知らせ」を聞いて(`collect`)優先順に並べる。起きたことをためる列は持たない。確認したかどうかは各機能の状態なので、知らせが重なっても、再起動しても、取りこぼさない。
- 知らせの見せ方(帯、残りの件数、Enter)は 05 章。

| ターゲット | ループ | 中身 |
|---|---|---|
| ホスト | `kyou-host` の SDL のループ(16 ms ごと) | 250 ms ごとに `update`。キーの入力も同じループ |
| ファームウェア | `app_main`(戻らない。250 ms ごと) | 同じ。次の刻みまでキューでボタンのイベントを待ち、来たらすぐ処理する。LVGL と LED はこのタスクだけから触る |
| ファームウェア | 入力のタスク(`src/firmware/main/input.cpp`、10 ms ごと) | UART・ボタンを読み、ログに出して、FreeRTOS のキュー(8 個)で `app_main` に渡す |
| ファームウェア | go-han の取得のタスク(`src/firmware/main/gohan.cpp`。接続先があるときだけ) | HTTPS で取って JSON を読み、いちばん新しい結果を 1 つ置く。`app_main` を待たせないように、もう 1 つの CPU で動かす(phase11b) |
| ファームウェア | 初期設定の Web サーバと名前の問い合わせ(DNS)のタスク(`setup_web.*`、`setup_dns.*`。初期設定の間だけ) | ページを出し、設定を受け取って保存する(phase12a) |
| ファームウェア | 設定画面の Web サーバのタスク(`home_web.*`。家の Wi-Fi につなぐ間) | ログインと設定の読み書き。再起動と消去は `app_main` に頼む(phase12b) |
| ファームウェア | ESP-IDF のタスク(Wi-Fi、SNTP など) | 時刻は `kyou::fw::clock()` から読む |

- `app_main` のスタックは 8192 バイト(`CONFIG_ESP_MAIN_TASK_STACK_SIZE`)。画面の描画と知らせがここで動き、QEMU で測った使用量は 3492 バイト(2026-12-16。既定の 3584 では残り 92 バイトだった)。入力のタスクは 3072 バイト。
- go-han の取得のタスクは 8192 バイト(実サーバとの HTTPS で測った使用量は最大 3880。QEMU、2026-12-27)。優先度はアイドルと同じ(1 にすると、暗号の計算が約 12 秒続く QEMU で、CPU 1 のウォッチドッグの警告が出た)。
- タスクのスタックの残りの最小を、減るたびに `kyou-board stack: free main 4716 input 1896 gohan 6020` と出し(go-han が無効なら 0)、`sim-test` が下限(2048、1024、2048)と比べる。保存を足したあとの実機の残りは 4636 と 1892(2026-12-16)。
- 固まったときの再起動(phase11c。[REQ-021](../requirements/REQ-021.md)、ADR-0036): `app_main` のループ、入力、アイドルのタスクは、ESP-IDF のタスクの見張り(TWDT。`src/firmware/main/watchdog.*`)で 30 秒進まなければ再起動する。go-han の取得は、時刻が合っているのに結果(成功も失敗も)が 15 分届かなければ、`app_main` が再起動する(`kyou::Overdue`)。起動のログに `kyou-board reset: watchdog (6)` のように理由を出す。
- 実機(2026-12-28、確認用のファームウェア `scripts/run.sh probe-device`): ループを固まらせると 30 秒で再起動し、13 秒後に時刻と go-han の予定が戻った。「済み」も残った。ループの遅れの最大は、`app_main` 407 ms、入力 12 ms。15 分の再起動は、数え方の単体テストまで。
- ゴミの日の表は起動時に読み、ログに `kyou-board rules: 4 items, 4 rules, 2 exceptions` と、保存した表か(`saved table`)、まだないか(`no table saved`)を出す。

## 初期設定(phase12a。[REQ-012](../requirements/REQ-012.md)、[REQ-013](../requirements/REQ-013.md))

`app_main` は、アプリのループの前に `run_setup`(`src/firmware/main/setup_mode.cpp`)を呼ぶ。確認済みの Wi-Fi があれば、つなぐ要求を出してすぐ戻る。なければ、つながるまでアプリのループには進まない。

| 部品(core) | 責務 |
|---|---|
| `wifi::SetupFlow`(`kyou/wifi_setup.hpp`) | 設定の型、読み書き、状態の移り方(07 章)、入力の検査、本体のパスワード |
| `wifi_page.hpp` | ページとやり取りする JSON、周りの Wi-Fi の一覧の整理 |
| `wifi::SetupScreens`(`kyou/setup_screens.hpp`) | 初期設定の間の画面と消灯(06 章) |
| `dns_reply.hpp` | 名前の問い合わせへの答え |
| `ResetHold`(`kyou/reset_hold.hpp`) | − と + の長押し。`App` が使い、5 秒で `update` の `reset` を立てる。消して再起動するのは `app_main` |

- `SetupFlow` に触るタスクは、いつも 1 つだけ。アクセスポイントの間は Web サーバのタスク、確認中は `app_main`(Web サーバを出さない)。
- 保存・失敗・消去のあとは、電波の使い方を切り替えずに再起動する。
- スタックの残りの最小(実機、2026-12-30): 初期設定の `app_main` 約 4,100、Web サーバ 3,708(6,144 のうち)、DNS 3,016(4,096 のうち)バイト。

## 設定画面と機能の並び(phase12b。[REQ-008](../requirements/REQ-008.md)、[REQ-014](../requirements/REQ-014.md))

| 部品(core) | 責務 |
|---|---|
| `features`(`kyou/feature_settings.hpp`) | 機能の有効・無効と並びの形(08 章)、この版で使える機能との突き合わせ |
| `Login`(`kyou/login.hpp`) | 本体のパスワードの照合、間違いの回数、ログインの期限(ADR-0039) |
| `settings_page`(`kyou/settings_page.hpp`) | ページとやり取りする JSON |
| `info::Board`(`kyou/info_board.hpp`) | 情報の画面(06 章) |

- `app_main` が起動のときに 1 回だけ設定を読み、有効な機能だけを `App` に渡す。並びの先頭がふだんの画面で、情報の画面はいつも最後。無効の機能は作らないので、画面にも知らせにも出ず、go-han の取得のタスクも動かない。
- Web サーバのタスクは、NVS に書いて「再起動してほしい」「すべて消してほしい」という印を付けるだけ。`app_main` が印を見て、応答を送り終わる時間(1 秒)を置いてから行う。画面と機能のデータを、2 つのタスクが同時に触らない。
- 長押しで初期設定の画面に移る前に、設定画面のサーバを止める。
- スタックの残りの最小(実機、2026-12-31): Web サーバ 3,796(6,144 のうち)、`app_main` 約 3,800 バイト。

## ゴミの日の設定(phase13。[REQ-015](../requirements/REQ-015.md)、[REQ-018](../requirements/REQ-018.md)、[REQ-023](../requirements/REQ-023.md)、ADR-0041、ADR-0042)

| 部品(core) | 責務 |
|---|---|
| `area_table.hpp` | 今と次の年度の表の切り替え、保存の前の検査、1 年の一覧 |
| `garbage_settings.hpp` | 表と時刻の保存の形(08 章)、起動時の読み込み、検査してからの保存 |
| `garbage_page.hpp` | ページとやり取りする JSON |
| `settings_file.hpp` | 書き出しのファイルの形、読み込み |
| `json_depth.hpp` | 深く入れ子にした JSON を、読む前に断る |

- ページ(`pages/garbage.html`)は、プリセットと入力の欄を持ち、欄の中身をルールのテキストにして送る。正しいかどうかと 1 年の一覧は、本体のルールのコードが決め、ページは結果を出すだけ。
- 読み込むのは起動のときの 1 回だけ。保存すると再起動する(機能の並びと同じ)。
- 誤りは 20 個で読むのをやめ、一覧は品目をビットにして送る。どちらも、本体のメモリに収めるため。
