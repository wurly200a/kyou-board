---
reqs: [REQ-001, REQ-002, REQ-003, REQ-007, REQ-009, REQ-010, REQ-011, REQ-016, REQ-020, REQ-111, REQ-012, REQ-013, REQ-008, REQ-014]
state: draft
---

# 6. 表示・入力の設計

## 表示(ADR-0003)

- UI は LVGL 9.6.0(ADR-0013)。論理解像度 128×64、白黒。画面のコードは `src/ui/` にあり、3 ターゲットで同じ。
- LVGL の表示は I1(1bit)で作り、画面全体を 1 枚のバッファ(1KB)に描く。描き終わると、1bit のフレーム
  (行ごとに 16 バイト、MSB が左、1 = 点灯)を表示の HAL `kyou::ui::DisplaySink::present()` に渡す。
- 表示の HAL の実装(すべて同じ 1bit のフレームを受け取るので、3 ターゲットの画面は画素単位で一致する):

| 実装 | ターゲット | 変換 | 場所 |
|---|---|---|---|
| `MemoryDisplay` | ホスト(単体テスト・スナップショット) | なし | `src/host/display_memory.hpp` |
| `SdlDisplay` | ホスト(`run-host`) | 4 倍に拡大して SDL ウィンドウへ(LVGL の SDL ドライバは使わない) | `src/host/display_sdl.*` |
| `QemuDisplay` | QEMU | RGB565 の 4 倍にして仮想パネル(`esp_lcd_qemu_rgb`)へ | `src/firmware/main/display_qemu.*` |
| `OledDisplay` | 実機 | SSD1306 のページ形式(縦 8 画素 = 1 バイト)にして I2C で転送。左右・上下とも反転 | `src/firmware/main/display_oled.*` |

- ファームウェアは QEMU と実機で同じ。起動時に QEMU の仮想パネルを試し(実機ではドライバが `ESP_ERR_NOT_SUPPORTED` を返す)、
  なければ I2C をスキャンして OLED(0x3C / 0x3D)を使う。起動ログに `kyou-board display: ...` の行を出す。
- 実機の OLED: SSD1315(ESP-IDF の SSD1306 ドライバで動く)、I2C アドレス 0x3C、SCL = GPIO22、SDA = GPIO23、400kHz(2026-11-29 に実機で確認)。

### 画面スナップショット(REQ-111)

- `scripts/run.sh snapshot` が、ホストで各画面を描いて `docs/images/screens/<名前>.png`(4 倍、1bit)に書く。同じ入力からは同じバイト列。
  画面を変えたら実行してコミットする(ADR-0015)。
- CI の `snapshot-check` が、コミット済みの PNG と今のソースで描いたものをバイト単位で比べる(違えば失敗)。
- 設計書の PDF(`scripts/run.sh doc`)は、コミット済みの PNG をこの章の画像として取り込む(ビルドは要らない)。
- QEMU の画面は `sim-test` がコミット済みの PNG と画素単位で比べる。

![リマインダーの画面(phase08a。2026-12-16 15:00 の例。ホストで描画、128×64 を 4 倍)](../images/screens/today-tomorrow.png){width=50%}

## リマインダーの画面(phase08a。[REQ-001](../requirements/REQ-001.md))

- 中身は core の `kyou::reminder::make_view(ルール, 今の時刻, 「済み」の状態)`(`View`)が作る。文字列(日付・時刻、文、次の収集)もここで作り、画面(`Ui::show(screen)`、`src/ui/src/reminder_screen.cpp`)は配置と絵だけ。
- フォント: PixelMplus 12 の ASCII と JIS X 0208(第 2 水準の漢字まで)を 1bit にした `kyou_font_12`(行の高さ 14 px。ADR-0025、ADR-0033)。フォントにない字と壊れた文字は「〓」で出す(`kyou::ui::displayable`。[REQ-016](../requirements/REQ-016.md))。
- 4 行の配置(上端の y): 0 日付・曜日・時刻(`12/16(水) 15:00`)、14 横線、16「今日」、31「明日」、49 知らせ(通知と「済み」の文は下の「通知と「済み」」の節。それ以外は、今日・明日に出ていない品目のうち次の収集がいちばん近いもの。例「次の可燃 12/18(金)」)。
- 品目は 12×12 のアイコン + 表示名(漢字 2 文字。ルールの `short=`・`icon=`。ADR-0026)。品目がない日は「なし」、3 品目以上はアイコンだけ。
  アイコンは炎(可燃)・びん(資源)・電球(不燃)・枝(剪定枝木)の点の絵(`src/ui/src/icons.cpp`)。
- 時刻が合うまでは「時刻を合わせています」と「Wi-Fi を確かめて」、ルールに誤りがあれば「ルールに誤り」を、表をまだ入れていなければ「ゴミの日が未設定」と設定画面の開き方を、今日・明日の行の代わりに出す。
- 表の期間が終わる 30 日前から、次の年度の表がなければ、4 行目に「4月からの分を設定」のように出す。期間を過ぎても、同じ曜日で知らせ続ける(ADR-0041)。
- 描き直し: 250 ms ごとに画面の中身(`kyou::Screen` = ゴミ出しの `View` と知らせの帯)を作り、前と変わったときだけ描く(ふつう 1 分に 1 回。日付の変わり目もこれで描き直る)。ホストは SDL のループ、ファームウェアは `app_main` のループ(03 章)。
- 2026-12-13 に実機の OLED で確かめた(wurly200a。画面・字の読みやすさ・アイコンの絵(スナップショットで)を OK。写真 `docs/hw/photos/2026-12-13-01-reminder-screen.jpg`)。

| スナップショット | 場面 |
|---|---|
| `today-tomorrow.png` | 2026-12-16(水)15:00。今日なし、明日 資源・枝木、次の可燃 12/18(金) |
| `no-items.png` | 2026-12-31。年末年始の休みで今日・明日ともなし |
| `unset.png` | 表をまだ入れていないとき |
| `next-table.png` | 期間の終わりが近く、次の年度の表がないとき |
| `three-items.png` | 3 品目の日(アイコンだけ。テスト用のルール) |
| `unsynced.png` | 時刻が合う前 |
| `notify-evening.png` | 2026-12-16(水)20:00。前の晩の知らせ。`sim-test` の固定の時刻と同じ |
| `done-evening.png` | 同じ時刻で、明日の分を「済み」にしたあと(`sim-test` でも照合) |
| `notify-morning.png` | 2026-12-17(木)6:30。当日の朝の知らせ |
| `done-morning.png` | 2026-12-17(木)6:45。今日の分を「済み」にしたあと |

![年末年始の休み(no-items)](../images/screens/no-items.png){width=40%} ![3 品目の日(three-items)](../images/screens/three-items.png){width=40%}

## 通知と「済み」(phase08b。[REQ-002](../requirements/REQ-002.md)、[REQ-003](../requirements/REQ-003.md)、ADR-0027)

| 時刻(JST) | 対象の日 | 知らせ(対象の日に品目があり、済みでないとき) | 「済み」・取り消し |
|---|---|---|---|
| 20:00〜24:00 | 翌日 | 前の晩: 4 行目を反転の帯にして「明日 資源・枝木」、LED 点滅 | 翌日に対して |
| 0:00〜6:00 | 当日 | なし | 当日に対して |
| 6:00〜9:00 | 当日 | 当日の朝: 4 行目を反転の帯にして「今日 資源・枝木」、LED 点滅 | 当日に対して |
| 9:00〜20:00 | — | なし | 何もしない(ログだけ) |

- 境目は始まりを含み、終わりを含まない。表の時刻は既定の値。設定画面で、前の晩の始まり(17:00〜23:30)と、当日の朝の始まり・終わり(4:00〜12:00)を 30 分刻みで変えられ、それぞれ切れる(`kyou::reminder::Hours`、ADR-0041)。
- 「済み」は収集日に付ける。前の晩に「済み」にすると、翌朝も知らせない。状態(`DoneState`)は日付 1 つで、保存するので再起動しても残る(08 章)。
- 「済み」の日は、行の右端に「済」を出す(9:00 を過ぎても、その日の行にある間は残る)。取り消せる時間帯は 4 行目に「右上で取り消し」を出す。
- 品目のない日、時刻が合う前、ルールに誤りがあるときは、知らせず、「済み」にもしない。
- ボタンは Enter(BOOT)だけを使い、「済み」と取り消しを切り替える(`kyou::reminder::on_enter`。押下だけ)。知らせか「済み」が変わってから約 1 秒は受けない(二度押しですぐ取り消さない。phase11a Step 0)。−(SW2)と +(SW1)は画面の切り替え(下の「画面の並び」)。割り当ての判断は ADR-0032(ADR-0027 の 2 個の割り当てを置き換えた)。
- ログ: `kyou-board reminder: done 2026-12-17`、`undo 2026-12-17`、何もしないときは理由(`enter ignored (outside the hours)` など)。
- 実機(2026-12-27、wurly200a): 時計だけを差し替えたファームウェアで、筐体の蓋の上から 3 つのボタンを押し、前の晩の帯、済み、取り消し、続けて 2 回押しても取り消されないこと、− / + で何も起きないことを確かめた。当日の朝(可燃)の済みと取り消しは、同じときのログで確かめた。
- 実機(2026-12-15、wurly200a。2 個のボタンの割り当てのとき): 当日の朝の帯と点滅、SW1 で済み、SW2 で取り消しを確かめた。2026-12-16 に、時計だけを差し替えたファームウェア(`scripts/probe/fake-clock/`)で、前の晩の知らせ・済み・取り消しと、前の晩に「済み」にした翌朝は知らせないことを確かめた。

![前の晩の知らせ(notify-evening)](../images/screens/notify-evening.png){width=40%} ![「済み」のあと(done-evening)](../images/screens/done-evening.png){width=40%}

![当日の朝の知らせ(notify-morning)](../images/screens/notify-morning.png){width=40%} ![「済み」のあと(done-morning)](../images/screens/done-morning.png){width=40%}

### 知らせの帯と、重なったとき(phase11a Step 2。[REQ-009](../requirements/REQ-009.md)、ADR-0032)

- 知らせは、どの機能のものも 4 行目の反転の帯に、優先順に 1 件ずつ出す: ゴミ出し → 雨 → 予定の変更(`kyou::NoticeKind` の並び)。同じ種類は機能が出した順。
- 残りの件数は帯の右端に「+1」と出す。文が入りきらなければ短い文(「明日 可燃ほか」)にする(`kyou::make_band`。文に使える幅は 126 px)。
- Enter は先頭の知らせだけを確認する。先頭が変わってから約 1 秒と、まだ画面に出していない知らせに対しては受けない(`kyou-board enter: ignored (too soon)`)。知らせがなければ、Enter は今の画面の機能に渡る。
- 全部を確認するか、時間帯が終わるまで、LED が点滅する。食事の変更だけのときは、22:00〜6:00 は点滅させず、帯だけを出す(`Notice::quiet`)。
- 今、知らせを出すのはゴミ出しと go-han。重なったときの動きは、試験用の機能を足した単体テスト(`src/host/tests/test_notice.cpp`)で確かめている。

### 画面の並び(phase11a Step 3。[REQ-007](../requirements/REQ-007.md)、ADR-0032)

- 画面は機能ごとに 1 つで、環に並ぶ(`kyou::PageRing`)。− で前、+ で次へ。端まで行くと反対の端に回る。
- 最後の操作(Enter も数える)から 30 秒で、ふだんの画面(1 番目)に戻る。1 番目は設定画面で選べる。選んでいなければ、go-han の接続先があれば go-han、なければゴミ出し([REQ-008](../requirements/REQ-008.md))。情報の画面だけは、30 秒ではなく消灯のとき(1 分)に戻る。
- 知らせの帯は、どの画面でも同じ場所に重なる。
- 有効な機能のあと、いちばん最後に情報の画面が並ぶ。go-han の接続先があり、何も設定していなければ、go-han の予定 → ゴミ出し → 情報の 3 つ。画面が変わると `kyou-board page: 2/3` のようにログに出る。

### 画面の自動消灯(phase11c。[REQ-020](../requirements/REQ-020.md)、ADR-0035)

- 起動か最後のボタンの押下から 1 分で、画面を消す(`App::kScreenOffTicks`)。時刻が合う前も同じ。
- 消えているときの押下は、どのボタンでも点けるだけ。「済み」・確認・切り替えはしない。点いてから約 1 秒は Enter を受けない。点いたときは、30 秒で戻る動きがあるので、いつもふだんの画面。
- 知らせがあっても画面は点けず、LED だけが点滅する。消えている間も画面の中身は描き続け、点けるとすぐ今の画面が出る。
- `App::update` が `screen_on` で伝え、表示の HAL の `DisplaySink::set_on` に渡す。実機は OLED の表示を止める命令(OLED は ESP32 と別に動くので、送らないと最後の画面が残る)、QEMU とホストのウィンドウは真っ黒にする。
- ログは `kyou-board screen: off` / `on`。QEMU では UART の `screen off` で、1 分を待たずに消せる(`sim-test` 用。実機では受けない)。
- 実機(2026-12-29、wurly200a。架空の時計と予定のファームウェア): 1 分で消えること、消えたまま LED が点滅すること、最初の Enter で点いて帯が見えること、次の Enter で確認になることを確かめた。消えているときの − と + は、単体テストまで。

### 情報の画面(phase12b。[REQ-014](../requirements/REQ-014.md))

- 題は「ブラウザで設定」。名前(`kyou-7f3a.local`)、アドレス、本体のパスワードを出す。Wi-Fi が切れていれば「Wi-Fi が切れています」。描くのは `src/ui/src/info_screen.cpp`。
- 下の行が隠れないように、この画面だけは知らせの帯を重ねない。見えない知らせを確認しないように、Enter は時間を数え直すだけにする。LED は点滅を続ける。
- 本体のパスワードを読みながら入れる間は出したままにする。初めは 30 秒で戻していたが、実機で入れている途中に戻ったので、1 分の消灯まで残す形にした(wurly200a の回答、会話、2026-12-31)。

![情報の画面(値は架空)](../images/screens/info.png){width=50%}

## 初期設定の画面(phase12a。[REQ-012](../requirements/REQ-012.md))

中身は core の `kyou::wifi::SetupScreens`、描くのは `src/ui/src/setup_screen.cpp`。アプリの画面(`kyou::App`)の代わりに出す。

| 画面 | 出るとき | 中身 |
|---|---|---|
| Join | 設定がなく、スマートフォンがつながっていない | QR コード(64×64)と、本体の名前・パスワード(5 文字ずつ 2 行) |
| Open | スマートフォンがつながった | ブラウザで開くアドレス |
| Connecting | 保存した Wi-Fi を確かめている | 家の Wi-Fi の名前 |
| Failed | つながらなかった | 理由(パスワード / 見つからない / 分からない)。ボタンを押すかスマートフォンがつながるまで残す |

![初期設定の案内(名前とパスワードは架空)](../images/screens/setup-join.png){width=50%}

- QR コードは LVGL の `lv_qrcode`。1 マス 2 画素で、余白は 3 画素。実機の OLED から iPhone で読めた(wurly200a、2026-12-30)。
- ボタンは画面を点けるだけ。Failed が点いているときだけ、Join に進む。
- 画面は、最後のボタンかスマートフォンの接続から 10 分で消える。
- ログは `kyou-board setup: screen join` のように、画面の種類だけを出す。
- QR コードの部品を消すときに、LVGL が `lv_image_src_get_type: ... invalid magic` というエラーのログを出すことがある。LVGL 9.6.0 の `lv_canvas` が、画像ではなくポインタの置き場所を渡しているため。値を 1 バイト読むだけで、表示とメモリには影響しない。

## 初期設定に戻す長押し(phase12a。[REQ-013](../requirements/REQ-013.md))

- − と + を 2 秒以内に続けて押し、そのまま 5 秒たつと、Wi-Fi の設定と本体のパスワードを消して再起動する。1 秒たつと「Wi-Fi を消します」と残りの秒数を出し、途中で離すとやめる。
- 「2 秒以内」は、片方の解放を取りこぼしたときに、あとの 1 回の押下で消えないようにするため。
- 画面が消えているときも同じで、押すと点く。この間の Enter は受けない。
- 「済み」と、確認した食事の予定は残る。
- ログは `kyou-board wifi: erasing after a longer hold` → `erase cancelled` か `erased, restarting`。
- 実機(2026-12-30、wurly200a): 途中で離すと消えないこと、5 秒で消えて QR コードの画面に戻ること、「済み」が残ることを確かめた。

![長押しの途中](../images/screens/reset-hold.png){width=50%}

## go-han の画面と変更の知らせ(phase11b。[REQ-010](../requirements/REQ-010.md)、[REQ-011](../requirements/REQ-011.md))

- 状態・知らせ・画面の中身は core の `kyou::meals::Board`、絵は `src/ui/src/meals_screen.cpp`。接続先がなければ `Board` をアプリに足さない(画面も知らせも増えない)。
- 表は 3 日 × 4 人。日は「27日」「28月」、名前は先頭の 1 文字。1 人につき昼・夕の順に、家・弁当(包み)・×(なし)の絵。データのないところは横棒。5 人以上は 4 人ずつ、5 秒ごとに替わる。
- 知らせの帯が出ている間は、行を詰めて 3 日とも見せる。確認していない変更のます目は反転する。
- 表を出せないとき: 最初の取得まで「取得しています」。1 時間取れなければ「取得できません」と「最後の取得 15:00」(前の日なら「26日15:00」)。トークンが違えば 2 行目は「トークンを確かめて」で、一度も取れていなければ 1 時間を待たずに出す。
- 変更の知らせ: 2 件までは 1 件ずつ、近い食事から「明日夕 た 家→×」(絵は表と同じ)。3 件以上は「食事の変更 4件」の 1 件にまとめ、Enter 1 回で全部を確認する。何を変更とみなすかは 07 章。
- 時刻が合うまでは「時刻を合わせています」と「Wi-Fi を確かめて」。
- ゴミ出しの知らせもこの画面の帯に出て、Enter で「済み」になる。「済み」の取り消しは、ゴミ出しの画面で Enter。
- 帯の文の中の絵は、私用領域の字(`kyou::meals::meal_mark`)で表し、描くときに置き換える。
- ログは件数だけ: `kyou-board meals: 1 unconfirmed`、`confirmed 1`。名前と中身は出さない。
- 実機(2026-12-27、wurly200a): 自宅の go-han の予定の画面(名前の 1 文字と絵の読みやすさ)を OK。go-han につながない確認用のファームウェア(`scripts/probe/fake-meals/`)で、ゴミ出しとの重なり(「+1」と順)、変更の帯、反転、点滅、Enter で消えることを確かめた。ふだんの画面が go-han で、30 秒で戻ることも確かめた。まとめた知らせと夜間の点滅なしは、単体テストと QEMU まで。

![go-han の予定(meals。名前と予定は架空)](../images/screens/meals.png){width=40%} ![変更の知らせ(meals-change)](../images/screens/meals-change.png){width=40%}

![ゴミ出しの知らせが出たとき(meals-garbage)](../images/screens/meals-garbage.png){width=40%} ![まとめた知らせ(meals-many)](../images/screens/meals-many.png){width=40%} ![取得できない(meals-failed)](../images/screens/meals-failed.png){width=40%}

`meals-garbage.png`、`meals-change.png` と、確認したあとの `meals-confirmed.png` は、`sim-test` でも照合する。

## 入力(ADR-0005)

- 入力は「ボタンのイベント」(`kyou::ButtonEvent`: 押下 / 解放、出どころ、どのボタンか(`ButtonId`: `Minus`・`Plus`・`Enter`))として上げる。型と、ハードウェアに依存しない処理は core の `kyou/input.hpp` にある(phase05a)。
- 入力の出どころ:

| ターゲット | 入力 | 読み方 | 場所 |
|---|---|---|---|
| ホスト | ← キー(−)、→ キー(+)、Enter キー。Esc は終了 | SDL のイベントループ(`SdlDisplay::pump()`)。キーの自動の繰り返しは無視 | `src/host/display_sdl.*` |
| QEMU | UART0 のコマンド `btn <minus\|plus\|enter> <press\|release>` | 入力のタスクが 10 ms ごとに UART0 を待たずに読み、行にまとめる(`LineBuffer`、`parse_uart_command`)。知らない行には `kyou-board uart: unknown command '...'` | `src/firmware/main/input.*` |
| 実機 | BOOT ボタン(GPIO0 = Enter)と外付けのタクトスイッチ 2 個(SW2 = GPIO19 が −、SW1 = GPIO21 が +。ADR-0020)。どれも内蔵プルアップで、押すと Low。UART0 のコマンドも | 同じタスクで GPIO も読む(ボタンごとにチャタリングの除去)。QEMU では GPIO を読まない | `src/firmware/main/input.*` |

- チャタリングの除去(`Debouncer`)は GPIO だけにかける: 10 ms ごとに読み、今と違う値が 3 回続いたら変化とみなす(30 ms)。キーと UART のコマンドは揺れがないので、そのままイベントにする。
- UART0 はログと同じポート。ESP-IDF の UART のドライバを入れても `printf` の出力はそのまま出る(phase05 Step 0 の調査 1)。
- イベントごとにログの行を出す(3 ターゲットで同じ形): `kyou-board input: enter press (key|uart|gpio)`、`kyou-board input: enter release (...)`。ほかのボタンは `minus`・`plus`。
  ファームウェアは入力を始めるときに `kyou-board input: ready (uart)`(実機では `(uart, minus gpio19, plus gpio21, enter gpio0; led gpio32)`)を出す。

## LED

- LED の HAL は `kyou::Led`(core の `kyou/led.hpp`。点ける・消すだけ)。実機は外付けの LED(GPIO32 → LED → 470 Ω → GND、High で点灯。ADR-0020)を `GpioLed` で動かす。QEMU は `NoLed`(何もしない)、ホストは `TitleLed`(ウィンドウのタイトル `kyou-board (LED on|off)`)。
- 点滅は `kyou::App` が行う: 出ている知らせがある間、0.5 秒点灯・0.5 秒消灯。ログは点滅のたびには出さず、モードが変わったときだけ `kyou-board led: blink` / `kyou-board led: off` を出す(3 ターゲットで同じ)。
- 下の 2 件は、押すたびに LED を反転する前の動き(phase05。phase08b でやめた)での確認。
- 2026-12-12 に、ホストの Space(wurly200a、#116)と実機の BOOT ボタン(wurly200a。6 回押して 6 回の押下・解放と交互の on/off、二重の反応なし)で確かめた。
- 2026-12-12 に、実機の外付けのボタンと LED で確かめた(wurly200a。14 回押して 14 回の押下・解放、LED が交互に点いて消えた、二重の反応なし。`docs/hw/wiring.md`、phase05b)。
