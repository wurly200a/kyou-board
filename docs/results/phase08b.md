# Phase 08b 結果: 通知と「済み」

- 期間: 2026-12-14 〜 2026-12-16
- prompt: `docs/prompts/phase08b.md`(Addendum の有無: あり。Step 0 の承認、前の晩の実機の確認を後に回す)

## Step 0 の結果

親の Step 0(`docs/results/phase08.md`)で形は決まっているので、残りの確認だけをした。新しく測ったものはない(今のコードを読んだ)。

### 今のつくりで分かったこと(読んだ)

- **ボタンの区別がない。** `kyou::ButtonEvent` は「押下・解放」と「出どころ」(`InputSource`: Key・Uart・Boot・Button・Button2)だけを持つ。実機の SW2 は `Button2` で区別できるが、UART とホストのキーは 1 つのボタンしかない(`parse_button_command` は `btn press` / `btn release` だけ、ホストは Space だけ)。
- **SW2 は読んでいる。** 実機の入力のタスク(`src/firmware/main/input.cpp`)は BOOT・SW1(GPIO21)・SW2(GPIO19)をチャタリングを除いて読み、ログ `kyou-board input: button press (button2)` を出している(phase05b)。配線の変更は要らない。
- **イベントはループに届かない。** 入力のタスクは `LedToggle` を直接呼ぶ。アプリのループ(`app_main`)とのあいだにキューがない。ホストは SDL のコールバック(`on_button`)が同じスレッドで呼ばれる。
- **LED はログを出す。** `LogLed`(QEMU)も `GpioLed`(実機)も、`set()` のたびに `kyou-board led: on/off` を出す。点滅させると 1 秒に 2 行のログになる。
- **`sim-test` の固定の時刻は 15:00**(通知の時間帯の外)。今は `btn press` で `led: on`(`LedToggle`)を確かめている。

### 決めること 1: ロジックの形

`kyou::reminder` を次のように広げる(08a の `make_view` の形を保つ)。

```cpp
// 「済み」の状態(RAM。保存は phase09)。済みにした収集日を 1 つ持つ
struct DoneState { std::optional<std::chrono::year_month_day> date; };

enum class Notify { None, Evening, Morning };   // 今の知らせ
enum class LedMode { Off, Blink };

struct DayView { std::vector<ItemView> items; bool done = false; };   // done: 右端に「済」
struct View {
    ...(08a のまま)
    Notify notify = Notify::None;   // Evening: 4 行目を反転の帯、Morning: 「今日」の行を反転の帯
    LedMode led = LedMode::Off;
};

View make_view(const ParseResult& rules, std::optional<sys_seconds> now, const DoneState& done);

enum class Button { Done, Undo };
// ボタンの押下で「済み」の状態を変える。変えたかどうかと、ログの 1 行を返す
ButtonResult on_button(const ParseResult& rules, std::optional<sys_seconds> now, Button b, DoneState& done);
```

- 文字列(4 行目の「明日 資源・枝木」「ボタンで「済み」」「済み 取り消しは左」)は、08a と同じく core が作る。画面は `notify`・`done` を見て、帯と「済」を描くだけ。
- `LedMode` は `View` に入れる(`View` が変わったときだけ描くので、モードの変化もそこで分かる)。点滅の点灯・消灯の切り替えはループが行う(決めること 4)。

### 決めること 2: 時間帯の境目と「済み」の規則

| 時刻(JST) | 対象の日 | 知らせ(対象の日に品目があり、済みでないとき) | 「済み」・取り消し |
|---|---|---|---|
| 20:00 ≦ t < 24:00 | 翌日 | 前の晩: 4 行目を反転の帯、LED 点滅 | 翌日に対して |
| 0:00 ≦ t < 6:00 | 当日 | なし | 当日に対して |
| 6:00 ≦ t < 9:00 | 当日 | 当日の朝: 「今日」の行を反転の帯、LED 点滅 | 当日に対して |
| 9:00 ≦ t < 20:00 | — | なし | 何もしない(ログだけ) |

- 境目は「始まりを含み、終わりを含まない」(20:00:00 から通知、9:00:00 で止まる)。親の決めること 3 の「0:00〜9:00 は当日」はこの表のとおり。
- 対象の日に品目がなければ、押しても何もしない(ログだけ)。
- **「済み」は収集日に付ける。** 前の晩に「済み」にすると、翌朝の通知も出ない(同じ収集日の「済み」だから)。推奨の理由: 前の晩に出す人が、朝にもう一度止める手間がない。
  ほかの案は「前の晩と朝を別々に済みにする」(朝にもう一度知らせる。夜は用意しただけ、という使い方に合う)。**決めてほしいこと 1**。
- 「済」の表示は、通知の時間帯の外でも対象の日が「今日」か「明日」の行にある間は出す(9:00 を過ぎても、その日の行に「済」が残る)。
- 「済み」の状態は、済みにした日が過ぎたら捨てる(`make_view` は見ないだけ。次に済みにしたときに上書き)。持つのは 1 日分だけ(同時に対象になるのは 1 日だけなので)。
- 4 行目: 通知中は親の案の文。済みで、かつ取り消せる時間帯なら「済み 取り消しは左」。それ以外は 08a のとおり(次の収集)。
- 未同期・ルールの誤りのときは、通知も「済み」もしない。

### 決めること 3: ボタンの区別(入力の型)

- `ButtonEvent` に「どのボタンか」を足す: `enum class ButtonId { First, Second }`。出どころ(`InputSource`)は今のまま。
  - First: SW1・BOOT・ホストの Space・UART の `btn press`
  - Second: SW2・ホストの Backspace・UART の `btn2 press`(`btn2 release` も)
  - `InputSource::Button2` は出どころとして残す(ログで実機のどのボタンかが分かる)
- ログの行: `kyou-board input: button press (uart)`(今のまま)と `kyou-board input: button2 press (uart)`。sim-test はこの文字列で判定する。
- アプリ層の `Button { Done, Undo }` への対応(First = 済み、Second = 取り消し)はループの側に 1 か所だけ書く。実機で使ってから入れ替えやすくする(親の prompt の Addendum「使ってみないとわからない」)。
- 押下だけを使い、解放は無視する。チャタリングは今の `Debouncer`。同じボタンを 2 回押しても「済み」は 1 回と同じ(冪等)。

### 決めること 4: イベントの受け渡しと LED の点滅

- **ファームウェア:** 入力のタスクは、イベントをログに出してから FreeRTOS のキュー(`ButtonEvent` を 8 個)に入れる。アプリのループは `vTaskDelayUntil` の代わりに、次の 250 ms の刻みまで `xQueueReceive` で待つ(押したらすぐ画面が変わる)。`LedToggle` と、入力のタスクからの LED の操作はやめる。
- **ホスト:** `on_button` の中でそのままロジックを呼ぶ(同じスレッド)。Backspace を足す。
- **点滅:** ループの 250 ms の刻みで、`LedMode::Blink` の間は 2 刻みごとに点灯・消灯を入れ替える(0.5 秒点灯・0.5 秒消灯 = 1 秒に 1 回)。親の「1 秒ごとに点滅」をこう読む。ずれは最大 1 刻み(推定。実機で見る)。
- **LED のログ:** 点滅のたびには出さない。モードが変わったときだけ `kyou-board led: blink` / `kyou-board led: off` を出す(ループの側)。`LogLed`・`GpioLed` の `set()` のログはやめる。ホストのウィンドウのタイトルは今のまま点滅に合わせて変える。
- タスクの数は増えない(入力のタスクと `app_main` のまま)。

### 決めること 5: `sim-test`

- 固定の時刻を **`2026-12-16 20:00:00 JST`**(水の夜。翌日 12/17 木は資源・枝木)に変える。08a の 15:00 の画面(`today-tomorrow.png`)は、ホストの `snapshot-check` で引き続き確かめる。
- 順番: hello → 画面の初期化 → 時刻の同期 → 画面 = `notify-evening.png` と `kyou-board led: blink` → `btn press` → `button press (uart)`・`led: off`・画面 = `done-evening.png` → `btn2 press` → `button2 press (uart)`・`led: blink`・画面 = `notify-evening.png`。
- 画面の照合(取り直しつき)を関数にして 3 回使う。見出しの時刻が 20:00 のうちに終える必要がある(同期から 60 秒)。手元の直近の `sim-test`(`logs/sim-test.log`、2026-12-14)は、タスクの開始から終わりまで 15 秒(同期は `15:00:00`、画面は 1 回目の取り直しで一致)。照合が 3 回になっても 60 秒には収まる見込み(推定。Step 3 で CI でも測る)。超えるなら、照合の前に見出しの行を除くなどを考える。
- 当日の朝は、単体テストとスナップショット(`notify-morning`、`done-morning`)で確かめる(QEMU を 2 回起動しない)。
- スナップショットを足す: `notify-evening`、`done-evening`、`notify-morning`、`done-morning`。

### 決めること 6: 通知の設計書の章(U-7)

- 推奨: **新しい章は作らず、`05-display-input.md` に「通知と『済み』」の節を足し、`reqs:` に [REQ-002](../requirements/REQ-002.md) を足す。** 通知は画面・LED・ボタンの組み合わせで、05 章(表示と入力)の中身と重なる。章を増やすと PDF の章立てと `book.yaml` も変わる。
- ほかの案: `05a-notification.md` のような新しい章(通知が大きくなったとき。M2 でスマートフォンへの通知を足すときに分ければよい)。
- 時刻の規則(決めること 2 の表)と「済み」の扱いは ADR にする(ADR-0027 の見込み)。

### 決めること 7: マニュアルと README

- `docs/manual/README.md` の目次(案):
  1. kyou-board とは(1 段落と画面の写真)
  2. 画面の見方(ふだん・前の晩・当日の朝・済み・時刻を合わせています。スナップショットの画像)
  3. ボタン(右 = 済み、左 = 取り消し。BOOT も済み)
  4. 知らせる時刻(前の晩 20:00〜24:00、当日の朝 6:00〜9:00。今は変えられない)
  5. 電源を入れ直したとき(時刻を合わせるまで待つ。「済み」は消える。phase09 まで)
  6. 困ったとき(「時刻を合わせています」が消えない → Wi-Fi、「ルールに誤り」、LED が点かない)
  7. 組み立て・書き込み・Wi-Fi の設定 → ガイドへのリンク
- README の先頭: 「今できること」に通知と「済み」を足し、写真を通知中の実機(Step 4 で撮る)に替える。
- `docs/deliverables.md` のマニュアルの行の「未定(phase08 で決める)」を、置き場所と更新の時期(画面・ボタン・通知が変わったフェーズの close)に書き換える。

### 作業計画

| Step | 内容 | マージ条件 | 依存 |
|---|---|---|---|
| 1 | core: `ButtonId`、`btn2` の解釈とログ。`kyou::reminder` の `DoneState`・`Notify`・`LedMode`・`on_button`、`make_view` の広げ。単体テスト(境目、対象の日、取り消し、品目なし、日付が過ぎたら捨てる、未同期) | 追加のみ(各ターゲットは今の `make_view` の呼び方のまま。`DoneState` は空で渡す) | — |
| 2 | 画面: 反転の帯と「済」。新しい字でフォントを作り直す。スナップショット 4 枚 | 追加のみ(帯と「済」は、まだ時刻から出ない) | 1 |
| 3 | 3 ターゲット: キュー、ループでのロジック・LED の点滅とログ、Backspace、`LedToggle` をやめる。`sim-test` を 20:00 の通知・済み・取り消しに | 動作変更 | 2 |
| 4(承認) | wurly200a の承認で実機に書き込み、wurly200a が通知・済み・取り消しを確かめる(20:00 か 6:00 を待つか、確かめる間だけ時刻をずらすかは Step 4 で相談)。ボタンの入れ替え・アイコンの絵を見直す。写真 | 文書のみ(見直しで直すならその変更も) | 3 |
| 5 | 05 章の節(U-7)、03・08 章、ADR、マニュアル、`deliverables.md`、README の先頭、ガイド。[REQ-002](../requirements/REQ-002.md)・[REQ-003](../requirements/REQ-003.md) を verified、未確定事項に結論 | 文書のみ | 4 |

- 積まずに、前の PR のマージ後に main から切る。Step 1 と 2 は依存するので並べない(画面が `View` の新しい項目を使う)。
- Step は 5 つで、分割はしない。

### 決めてほしいこと

1. 前の晩に「済み」にしたら、翌朝の通知も出さない(収集日に「済み」を付ける。決めること 2)でよいですか? それとも夜と朝を別々に済みにしますか?
2. ボタンの区別(`ButtonId`)、UART の `btn2 press`、ホストの Backspace(決めること 3)でよいですか?
3. LED は 0.5 秒点灯・0.5 秒消灯の点滅にし、ログはモードが変わったときだけ出す(決めること 4)でよいですか?
4. `sim-test` の固定の時刻を `2026-12-16 20:00:00 JST` に変え、通知 → 済み → 取り消しを確かめる(決めること 5)でよいですか?
5. 通知の設計書は新しい章にせず、05 章に節を足す(決めること 6)でよいですか?

## 要約

前の晩(20:00〜24:00)と当日の朝(6:00〜9:00)に、LED の点滅と画面の反転の帯で知らせ、SW1 で「済み」、SW2 で取り消せるようになった。ホスト・QEMU・実機で同じ動き。
使う人向けのマニュアル(`docs/manual/README.md`)を作り、README とガイドを今の動きに合わせた。

## PR

| Step | PR | マージ条件 |
|---|---|---|
| prompt | #159 | 文書のみ |
| Step 0 | #160 | 文書のみ |
| Step 1(通知と「済み」のロジック、2 個目のボタン) | #161 | 追加のみ |
| Step 2(反転の帯と「済」、フォント、スナップショット) | #162 | 追加のみ |
| Step 3(3 ターゲットへの接続、`sim-test`) | #163 | 動作変更 |
| Step 4(承認。実機の朝の確認) | #164 | 文書のみ |
| Step 5(設計書、ADR-0027、マニュアル、README、ガイド) | #165 | 文書のみ |
| 修正(`app_main` のスタックを 8 KB に) | #166 | 動作変更(メモリだけ) |

すべて wurly200a がマージ(2026-12-14〜16)。Step 5 だけ Step 4 の上に 1 段積んだ。

## REQ 達成状況

| REQ | 結果状態 | 根拠 |
|---|---|---|
| [REQ-002](../requirements/REQ-002.md) | verified | 前の晩: 実機(時計を差し替えたファームウェア、2026-12-16)、`sim-test`。当日の朝: 実機(2026-12-15、写真)。境目: `Req002_Notify.Boundaries`。点滅: `Req002_App.BlinksWhileNotifying` |
| [REQ-003](../requirements/REQ-003.md) | verified | 実機の SW1・SW2(ログと写真)、`Req003_Done.*`、`Req003_App.*`、`Req003_HostKey.SpaceAndBackspaceBecomeButtonEvents`、`sim-test` |

## 判断と理由

- 「済み」は収集日に付け、前の晩に済みにしたら翌朝も知らせない。時間帯は core の定数(ADR-0027。wurly200a の回答、#160 のコメント、2026-12-14)
- ループの中身は core の `kyou::reminder::App` に 1 つだけ置いた。ホストとファームウェアで動きがずれず、単体テストもできる
- LED のログは、モードが変わったときだけ出す(点滅のたびに出すと 1 秒に 2 行になる)
- ボタンの割り当て(右 = 済み、左 = 取り消し)は、実機で使ってもこのままでよい(wurly200a、会話、2026-12-15)
- 実機の前の晩の確認は、いったん後に回し(prompt の Addendum)、wurly200a の提案(会話、2026-12-16)で、時計だけを差し替えたファームウェアで済ませた
- スタックは測った使用量(3492 バイト)の 2 倍以上の 8192 バイトにした(#166)

## 設計書・文書の更新

- 更新: `docs/architecture/05-display-input.md`(通知と「済み」の節。U-7 をクローズ)、`03-software.md`(`App`、キュー、スタック)、`08-build-test-ci.md`(`sim-test`)、`09-decisions.md`(ADR-0027)、`docs/hw/wiring.md`(写真)、[REQ-002](../requirements/REQ-002.md)、[REQ-003](../requirements/REQ-003.md)
- 未反映: なし

## 成果物の更新

- 更新: マニュアル(`docs/manual/README.md`。新規)、README の先頭、組み立て・試し方のガイド、設計書 PDF、ファームウェア
- 更新しなかったもの: 回路図(配線の変更なし)、Release(`m1` で出す)

## 新規提案 REQ

- なし

## 証拠

- Step 4(実機。書き込みとモニタは wurly200a の承認でエージェントが実行、会話、2026-12-15): `captures/phase08b-board/2026-12-15-monitor.log`(git 管理外)。Wi-Fi につながり `kyou-board time: synced 2026-12-15 00:23:22 JST`。ログに SSID もパスワードもない(`.env.local` の値で検索)
  - ボタン(0 時台。対象は当日 12/15 の可燃): SW1 で `reminder: done 2026-12-15`、続けて押すと `already done`、SW2 で `reminder: undo 2026-12-15`。押下 1 回につきイベントは 1 回(チャタリングの二重の反応なし)
  - 当日の朝の知らせ(wurly200a が撮影、2026-12-15 7:10〜7:11。元は `captures/phase08b-board/` の `IMG_0067.MOV`・`IMG_0068.MOV`・`IMG_0069.HEIC`・`IMG_0070.HEIC`、git 管理外): 「今日」の行の反転の帯と LED の点滅 → SW1 で「済」が出て LED が消える → SW2 で帯と点滅が戻る。点滅は動画の明るさで測って点灯・消灯とも約 0.5 秒
  - wurly200a の確認(会話、2026-12-15): 帯の中の字は肉眼で問題なく読める(写真では薄く写る)。ボタンの割り当て(右 = 済み、左 = 取り消し)はこのまま
  - 前の晩の知らせ(2026-12-16。書き込みは wurly200a の承認、会話): 実際の 20:00 を待たず、時計だけを差し替えたファームウェア(`scripts/probe/fake-clock/`。スタックの修正入り)で確かめた。20:00 に `led: blink` → SW1 で `done 2026-12-17`・`led: off` → SW2 で `undo`・`led: blink` → SW1 で `done`・`led: off`。翌朝 6:00 から約 40 秒後まで `led: blink` は出ない。再起動なし。ログは `captures/phase08b-board/2026-12-16-monitor-test-clock.log`(git 管理外)。wurly200a も実機を見て OK(会話)
  - 確認のあと、通常のファームウェア(#166 と同じソース)に書き戻し、`synced 2026-12-16 00:31:48 JST` を確かめた
- 写真: `docs/hw/photos/2026-12-15-01-notify-morning.jpg`、`docs/hw/photos/2026-12-15-02-done-morning.jpg`(位置情報などのメタデータを消して JPEG にした)

## 問題・学び

- `app_main` のスタックがほとんど残っていなかった(2026-12-16)。実機の確認のために時計だけを差し替えたファームウェアを QEMU で動かすと、20:00 の知らせのあとに `stack overflow in task main` で再起動を繰り返した。測ると(`uxTaskGetStackHighWaterMark`、QEMU)、main のままの使用量は 3492 バイトで、既定の上限 3584 まで残り 92 バイト、差し替えた版は 3652 バイト。`CONFIG_ESP_MAIN_TASK_STACK_SIZE` を 8192 にした。`sim-test` は通っていたので、余裕のなさには気づけなかった(U-25)
- 実機の確認を「実際の時刻を待つ」形で計画し、時計を差し替える案を、調べずに大きな変更だと見積もって退けた。実際は数行で済み、5 分で前の晩から翌朝まで見られた。時刻に依存する確認は、先に時計の差し替えを考える

### ハーネスの観点

- PR: 8 本(最大の差分 571 行 = #163。積んだ段数の最大 1)
- マージ待ちで止まった回数: 7 回(どれも短い)
- 承認ゲート以外で人の介入が必要だった場面: 実機の確認の方法(時計の差し替え)を wurly200a が提案した
- 手順書どおりにいかなかった箇所: なし
- ハーネスに反映したこと: なし
- 反映しなかった改善候補: なし

## 次フェーズへの申し送り

- phase09(保存): 「済み」(`DoneState`。日付 1 つ)は RAM だけにあり、電源を切ると消える。保存の対象にする([REQ-006](../requirements/REQ-006.md))。マニュアルの「電源を入れ直したとき」も直す
- 知らせの時刻は `src/core/src/reminder.cpp` の定数。設定にするならここを置き換える
- 保存の処理を `app_main` に足すときは、スタックの使用量を測り直す(U-25)
