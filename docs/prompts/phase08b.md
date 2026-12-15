# Phase 08b: 通知と「済み」

- 作成日: 2026-12-14
- 対象 REQ: [REQ-002](../requirements/REQ-002.md), [REQ-003](../requirements/REQ-003.md)
- 設計書更新範囲: [REQ-002](../requirements/REQ-002.md) を `reqs:` に持つ通知の章(今はない。U-7。新しい章にするか、`05-display-input.md` に節を足すかは Step 0 で決める)、`docs/architecture/05-display-input.md`(通知の画面、ボタンの意味)、`docs/architecture/03-software.md`(入力のタスクからアプリのループへのイベントの受け渡し)、`docs/architecture/08-build-test-ci.md`(通知と「済み」の `sim-test`)。通知の時刻と「済み」の判断は ADR にする
- 成果物の更新: 使う人向けのマニュアル `docs/manual/README.md`(新しく作る。`docs/deliverables.md` の「未定」を書き換える)、README の先頭(今できること、写真)、組み立て・試し方のガイド(`flash-and-try.md` の「5. 試す」にボタンと通知)、設計書の PDF、ファームウェア
- 親フェーズ: `docs/prompts/phase08.md`(Step 0 の結果: `docs/results/phase08.md`)

## 目的

前の晩と当日の朝に LED と画面で知らせ、ボタンで「済み」にすると通知が止まり、もう 1 つのボタンで取り消せるようにする。
3 ターゲット(ホスト・QEMU・実機)で同じ動きにし、時刻を固定した単体テスト・スナップショット・`sim-test` で確かめる。これで phase08(リマインダーの統合)を閉じる。

## 前提・既知の事実

親の Step 0 で決まったこと(`docs/prompts/phase08.md` の Addendum「Step 0 の承認と分割」。wurly200a の回答、会話。wurly200a が #149 をマージ、2026-12-13)。再調査しない:

- 通知の時刻: 前の晩 20:00〜24:00(翌日に品目があれば)、当日の朝 6:00〜9:00(その日に品目があれば)。9:00 を過ぎたら済みでなくても止める。時刻は core の定数(設定の保存・変更は phase09)
- LED: 通知の間は 1 秒ごとに点滅。済みにしたら消す
- 画面: 前の晩は 4 行目を反転の帯にして「明日 資源・枝木」。当日の朝は「今日」の行を反転の帯にし(アイコンも反転)、4 行目「ボタンで「済み」」。済みは対象の日の行の右端に「済」、4 行目「済み 取り消しは左」。案は `docs/images/mockups/phase08/`(`scene-notify-evening.png`、`scene-notify-morning.png`、`scene-done.png`)
- ボタン: SW1(右、`button`)・BOOT・ホストの Space・UART の `btn press` = 「済み」。SW2(左、`button2`)= 取り消し。ホストのキーは Backspace、UART は `btn2 press` を足す。長押しは使わない。通知の時間帯の外では何もしない(ログには出す)
- 「済み」の対象: 前の晩(20:00〜24:00)は翌日、0:00〜9:00 は当日。「済み」は RAM に持ち、再起動で消える(保存は phase09)
- 確かめるための動き(押すたびに LED を反転する `LedToggle`)はやめる
- マニュアルは `docs/manual/README.md`(Markdown)。画面の見方(スナップショットの画像)、ボタン、通知の時刻、困ったとき。組み立てと Wi-Fi の設定はガイドへのリンク
- 2 個目のボタンの役目は、実機で使ってから見直せる形にする(親の prompt の Addendum。wurly200a の回答「使ってみないとわからない」)

08a で作ったもの(`docs/results/phase08a.md` の「次フェーズへの申し送り」):

- core の `kyou::reminder`(`kyou/reminder.hpp`)。`make_view(rules, now)` が `View`(`header`、`show_days`、`message`、`today`・`tomorrow` の `DayView`、`note`)を返す。`View` は `==` で比べ、変わったときだけ描く。08b で通知(反転の帯)と「済み」を足す
- 画面(`src/ui`)は `View` を描くだけ。反転したアイコンは `icon_image(icon, true)` にある。場面ごとのスナップショットは `snapshot-check` で照合
- ループ: ロジックを 250 ms ごとに呼ぶ。ホストは `kyou-host` の SDL のループの中、ファームウェアは `app_main` を戻らないループにしたもの(LVGL はここだけから触る)。入力は別のタスク(`src/firmware/main/input.cpp`)で、イベントをループに渡すしくみ(キュー)はまだない
- `sim-test` は SNTP サーバが固定の時刻(`2026-12-16 15:00:00 JST`)を返し、画面を `today-tomorrow.png` と照合する。今は `btn press` で LED のログ(`LedToggle`)を確かめている
- フォントは使う字だけ(`src/ui/fonts/kyou_font_12.c`)。新しい文字列(「済」「取り消しは左」など)を足したら `scripts/run.sh font` で作り直す。足りなければ `Req001_Font.*`・`Req001_Screen.EveryShownCharIsInTheFont` が落ちる
- 0 時の切り替わりは実機では見ていない(単体テストで確認済み)。08b の実機の確認で、見られれば見る

ほか:

- 取り込む `proposed` の REQ はない(2026-12-14 時点で `proposed` の REQ はなし)。「フェーズ未割当の課題」の U-7 は phase08 に移してあり、この phase で閉じる
- [REQ-002](../requirements/REQ-002.md) の未確定事項(通知時刻の既定値と設定方法、通知の強さ)と [REQ-003](../requirements/REQ-003.md) の未確定事項(取り消し)は、親の Step 0 で決まった。この phase で REQ に結論を書く

## Step 0: 調査・計画(ここまでやって止まる)

親の Step 0 で形は決まっているので、残りの確認だけをする。

- `View`・`DayView` に通知と「済み」を足す形と、ロジックの入出力(「済み」の状態の型、ボタンのイベントを受ける関数、LED の状態)
- 「済み」の状態をいつ捨てるか(対象の日が過ぎたら、など)と、通知の時間帯の境目(20:00・24:00・6:00・9:00 ちょうど)の扱い
- 入力のタスクからアプリのループへのイベントの受け渡し(FreeRTOS のキューなど)と、LED の点滅を誰が動かすか(ループの 250 ms で足りるか)
- 2 個目のボタンの入力: 実機の SW2(`button2`)は phase05b で配線済みか、ファームウェアの入力のタスクで読んでいるか。UART の `btn2 press`、ホストの Backspace
- `sim-test` で確かめること(固定の時刻を通知の時間帯にするか、照合する画面、`btn press` のあとの「済み」の画面と LED のログ)。08a の `today-tomorrow.png` の照合をどうするか
- 通知の設計書の章(U-7)を新しい章にするか、05 章の節にするか
- マニュアルの中身の目次と、README の先頭に載せる写真・画面
- 作業計画は親の results の表(08b の Step 1〜5)を基に、Step ごとのマージ条件と依存を確かめる
- 結果は `docs/results/phase08b.md` の「Step 0 の結果」に書く
- PR を出して承認を待つ(マージが承認)

## Step 1: アプリ層(通知と「済み」)(仮)

- やること: `kyou::reminder` に通知(前の晩・当日の朝)、「済み」と取り消し、LED の状態を足す。単体テスト(時間帯の境目、「済み」の対象の日、取り消し、日付の変わり目、未同期)
- マージ条件: 追加のみ(まだ画面・LED・ボタンにつながない)
- 完了確認: `scripts/run.sh test` が通る

## Step 2: 画面(通知の帯と「済」)とフォント(仮)

- やること: `src/ui` で反転の帯と「済」を描く。場面ごとのスナップショット(前の晩、当日の朝、済み)。新しい字でフォントを作り直す
- マージ条件: 追加のみ(通知の場面は、まだ時刻からは出ない)
- 完了確認: `scripts/run.sh test`、`snapshot-check` が通る

## Step 3: 3 ターゲットの入力・LED とシナリオテスト(仮)

- やること: ホスト(Space・Backspace)、QEMU(`btn press`・`btn2 press`)、実機(SW1・SW2・BOOT)のイベントをアプリのループに渡し、LED を点滅させる。`LedToggle` をやめる。`sim-test` で通知・「済み」の画面と LED のログを確かめる
- マージ条件: 動作変更
- 完了確認: `scripts/run.sh sim-test` が通る(CI も)。`run-host` でキーの操作ができる

## Step 4: 実機の確認(承認)(仮)

- やること: wurly200a の承認のうえで書き込み、wurly200a が実機で通知(LED の点滅・帯)、「済み」・取り消しを確かめる。2 個目のボタンの役目とアイコンの絵を、使ってみて見直す。0 時の切り替わりを見られれば見る
- マージ条件: 文書のみ(見直しで直すならその変更も)
- 完了確認: wurly200a の確認

## Step 5: 設計書・マニュアル・README(仮)

- やること: 通知の章(U-7)、05・03・08 章、ADR、マニュアル `docs/manual/README.md`、`docs/deliverables.md`、README の先頭、ガイド。[REQ-002](../requirements/REQ-002.md)・[REQ-003](../requirements/REQ-003.md) を verified にし、未確定事項に結論を書く
- マージ条件: 文書のみ
- 完了確認: `scripts/run.sh ci` が通る

## 完了条件

- [REQ-002](../requirements/REQ-002.md): 前の晩と当日の朝の指定時刻に LED(点滅)と画面(反転の帯)で知らせ、「済み」で止まる(単体テスト、スナップショット、`sim-test`、実機)
- [REQ-003](../requirements/REQ-003.md): ボタンで「済み」にでき、表示に反映され、チャタリングで二重に反応せず、QEMU の UART とホストのキーでも同じ操作ができる。取り消しもできる
- 各 REQ の未確定事項に結論が書かれ、U-7 がクローズしている
- マニュアル `docs/manual/README.md` があり、README の先頭が今の動きと一致する
- `scripts/run.sh ci` が通る
- 親の phase08 を、08b の close と一緒に閉じる

## 範囲外

- 「済み」・設定の保存と、再起動からの復帰(phase09)
- 通知の時刻を画面やスマートフォンから変えること(M2)
- ブザーなど、LED と画面のほかの知らせ方
- 配線・回路図の変更(必要になったら Step 0 で相談する)

## Addendum 2026-12-15: Step 0 の承認

wurly200a の回答(#160 のコメント、2026-12-14)。wurly200a が #160 をマージ(2026-12-15 JST)。

- `docs/results/phase08b.md` の「決めてほしいこと」1〜5 をすべて OK:
  1. 前の晩に「済み」にしたら、翌朝の通知も出さない(「済み」は収集日に付ける)
  2. ボタンの区別(`ButtonId`)、UART の `btn2 press`、ホストの Backspace
  3. LED は 0.5 秒点灯・0.5 秒消灯の点滅、ログはモードが変わったときだけ
  4. `sim-test` の固定の時刻を `2026-12-16 20:00:00 JST` にし、通知 → 済み → 取り消しを確かめる
  5. 通知の設計書は新しい章にせず、`05-display-input.md` に節を足す(U-7)
- 作業計画は results の表のとおり(Step 1〜5。分割なし)

## Addendum 2026-12-15: 前の晩の実機の確認を後に回す

wurly200a の依頼(会話、2026-12-15。「確認は後で行うので、ここまでで先に進めて」)。

- Step 4 は、実機の当日の朝の知らせ・「済み」・取り消しの確認までで PR にし、Step 5 に進む
- 実機の前の晩の知らせ(20:00〜24:00)と、前の晩に「済み」にした翌朝に知らせないことの確認は、後で wurly200a が行う。それまで [REQ-002](../requirements/REQ-002.md) は verified にしない(単体テストと `sim-test` では確認済み)
