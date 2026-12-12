# Phase 05a: 入力のイベントと LED の HAL(配線なし)

- 作成日: 2026-12-12
- 対象 REQ: なし([REQ-003](../requirements/REQ-003.md) の入力の土台。「済み」にする動きは phase08。[REQ-107](../requirements/REQ-107.md) は 05b)
- 設計書更新範囲: `docs/architecture/05-display-input.md`(入力・LED)、`docs/architecture/03-software.md`(HAL の表)、`docs/architecture/08-build-test-ci.md`(シナリオテスト)
- 成果物の更新: 設計書の PDF(Step 4)、組み立て・試し方のガイドの `docs/guide/flash-and-try.md`(BOOT を押して試す。Step 4)
- 親フェーズ: `docs/prompts/phase05.md`(Step 0 の結果: `docs/results/phase05.md`)

## 目的

配線を足さずに、3 ターゲットで同じ「ボタンのイベント」を受け取り、LED の HAL を呼べるようにする。
ホストは Space キー、QEMU は UART のコマンド、実機は BOOT ボタン(と UART のコマンド)から入力する。LED の代わりにログ(ホストはウィンドウのタイトルにも)を出す。

## 前提・既知の事実

親の Step 0 で決まったこと(`docs/prompts/phase05.md` の Addendum 2026-12-12。wurly200a の回答、#112 のコメント。wurly200a が #112 をマージ、2026-12-12)。再調査しない:

- QEMU の UART への注入は、`-serial mon:stdio` の標準入力に行を流せば読める(`scripts/run.sh probe-uart-qemu`、`docs/results/phase05.md` の調査 1)。UART0 に ESP-IDF の UART ドライバを入れても `printf` の出力は出る。
  ソケット(`-chardev socket`)は、つなぐ前の出力が残らないので使わない
- ボタンのイベントは押下・解放の 2 種類。チャタリングの除去は core に置き、10 ms ごとに読んで同じ値が 3 回続いたら変化とみなす(時刻と読んだ値を入れる純粋なロジック。ホストで単体テストする)
- LED の HAL は点ける・消すだけ。ホストと QEMU には LED がないので、ログに 1 行出す(ホストはウィンドウのタイトルにも出す)
- 入力の出どころ: ホスト = Space キー(Esc は今のまま終了)、QEMU = UART のコマンド `btn press` / `btn release`(ADR-0005。知らない行には `unknown command` を出す)、
  実機 = BOOT ボタン(GPIO0、起動後に読む)と UART のコマンド
- QEMU では GPIO を読まない(起動時の `qemu.open()` で QEMU と分かる)
- 確かめるための動き: 押すたびに LED が反転し、押下と LED のログを 1 行ずつ出す(形は `kyou-board input: button press`、`kyou-board led: on` の類。Step 1 で決める)。画面は変えない
- テスト: チャタリングの除去はホストの単体テスト(GoogleTest)。QEMU は `sim-test` を広げ、画面の照合のあとで `btn press` を送ってログを待つ(QEMU の標準入力を FIFO にする)
- 外付けのボタン・LED のピン(GPIO4・18・19・21 から)、配線、回路図は 05b
- 書き込みと動作確認は Ubuntu native の今の環境(`scripts/run.sh build` → `flash` → `monitor`)

## Step 0: 調査・計画(ここまでやって止まる)

親の Step 0 で形は決まっているので、残りの確認だけをする。

- 既存のコードのどこに入れるか(core・ui・host・firmware の分け方、LED の HAL を `kyou::ui` に置くか別の名前空間にするか)
- ログの行の形(押下・解放・LED・知らないコマンド)と、`sim-test` が待つ行
- 実機で GPIO0 を読む方法(内蔵プルアップの要否。DevKitC には外付けのプルアップがある見込み、要確認)と、10 ms ごとに読むタスクの置き方
- ホストのキーの入力の単体テストの方法(SDL のイベントを作って流す)
- 作業計画は親の results の表(05a の Step 1〜4)を基に、Step ごとのマージ条件と依存を確かめる
- 結果は `docs/results/phase05a.md` の「Step 0 の結果」に書く
- PR を出して承認を待つ(マージが承認)

## Step 1: ボタンのイベントとチャタリングの除去、LED のインターフェース

- やること: core にボタンのイベントの型とチャタリングの除去、LED の HAL のインターフェース。ホストの単体テスト
- マージ条件: 追加のみ(まだどこからも呼ばない)
- 完了確認: `scripts/run.sh test` が通る

## Step 2: ホスト(Space キー)

- やること: SDL のイベントループで Space をボタンのイベントにし、押すたびに LED の代わりのログとウィンドウのタイトルを変える。テスト
- マージ条件: 動作変更(ホストのデモの動き)
- 完了確認: `scripts/run.sh test` が通る。`scripts/run.sh run-host` で Space を押すとログとタイトルが変わる

## Step 3: ファームウェア(UART のコマンド、BOOT ボタン)と QEMU のシナリオテスト

- やること: UART0 のコマンドの読み取り、実機の BOOT ボタンの読み取り(QEMU では読まない)、LED の代わりのログ。`sim-test` で `btn press` を送り込んで確かめる
- マージ条件: 動作変更
- 完了確認: `scripts/run.sh sim-test` が通る(CI も)

## Step 4: 実機の確認と文書(承認)

- やること: wurly200a が実機に書き込み、BOOT ボタンを押してログが出ることを確かめる。設計書(05-display-input、03-software、08-build-test-ci)とガイド(`flash-and-try.md`)を更新
- マージ条件: 文書のみ
- 完了確認: wurly200a の確認(ログ)。`scripts/run.sh ci` が通る

## 完了条件

- 3 ターゲット(ホストの Space、QEMU の `btn press`、実機の BOOT)で同じボタンのイベントになり、LED の代わりのログが変わる
- チャタリングの除去の単体テストと、QEMU のシナリオテストが CI で通る
- `scripts/run.sh ci` が通る

## 範囲外

- 外付けのボタン・LED のピン、配線、回路図、ガイドの接続表(05b)
- ボタンで「済み」にすること、画面への反映、長押し(phase08)

## Addendum 2026-12-12: Step 0 の承認

wurly200a の回答(#114 のコメント、2026-12-12)。wurly200a が #114 をマージ(2026-12-12)。

- ログの行の形(`docs/results/phase05a.md` の決めること 2): OK
- LED のインターフェースを core に置く(決めること 1): OK
- 作業計画は results の表のとおり(Step 1〜4)
