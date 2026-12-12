# Phase 05a 結果: 入力のイベントと LED の HAL(配線なし)

- 期間: 2026-12-12 〜 2026-12-12
- prompt: `docs/prompts/phase05a.md`(Addendum の有無: あり。Step 0 の承認)

## Step 0 の結果

親の Step 0(`docs/results/phase05.md`)で形は決まっているので、残りの確認だけをした。新しく測ったものはない(QEMU の UART への注入は親の調査 1)。

### 決めること 1: コードの置き場所

| もの | 置き場所 | 理由 |
|---|---|---|
| ボタンのイベントの型(押下・解放)、チャタリングの除去、UART のコマンドの解釈 | core の `include/kyou/input.hpp`、`src/input.cpp` | ハードウェアに依存しない。ホストの単体テストで確かめられる |
| LED の HAL(点ける・消す) | core の `include/kyou/led.hpp`(インターフェースだけ) | 表示の HAL(`kyou::ui::DisplaySink`)は UI のものなので ui にあるが、LED は UI ではない。core に置けば ui に依存しない |
| 確かめるための動き(押すたびに LED を反転し、ログの行を作る) | core の `kyou/input.hpp` | 3 ターゲットで同じ動きとログにする。各ターゲットは、作った行を出すだけ |
| ホストの Space キー、LED の代わり(ログとタイトル) | `src/host/`(`display_sdl.*` の `pump()` からキーを渡す) | SDL のイベントループが 1 つなので、そこで受ける |
| UART のコマンド、BOOT ボタン、LED の代わりのログ | `src/firmware/main/input.*`(新規) | ESP-IDF の UART・GPIO・FreeRTOS に依存する |

- チャタリングの除去は、GPIO(BOOT)だけにかける。キーと UART のコマンドは揺れがないので、そのままイベントにする。

### 決めること 2: ログの行の形

| 場面 | 行 |
|---|---|
| 押下・解放 | `kyou-board input: button press (<出どころ>)`、`kyou-board input: button release (<出どころ>)`。出どころは `key` / `uart` / `boot` |
| LED | `kyou-board led: on`、`kyou-board led: off` |
| 知らない UART の行 | `kyou-board uart: unknown command '<行>'` |

- `sim-test` は `kyou-board input: button press (uart)` と `kyou-board led: on` を待つ。
- 今の起動ログの行(`kyou-board hello ...`、`kyou-board display: ...`)と同じく、`kyou-board <分類>: ...` の形にそろえた。

### 決めること 3: 実機の GPIO0 の読み方とタスク

- GPIO0 は入力にし、内蔵のプルアップを有効にする(押すと Low)。DevKitC のボード上に外付けのプルアップがあるかは確かめていない(不明)。ただ、ボタンの入力では内蔵のプルアップを有効にするのが普通の設定で、外付けのものと並んでも害はない。
  回避策として足すものではないので、測らずに決める。
- 入力のタスクを 1 つ作る。10 ms ごとに UART0 の受信を待たずに読み(行にまとめる)、QEMU でなければ GPIO0 を読んでチャタリングの除去に渡す。LVGL には触らない(画面は変えない)。
- UART0 には ESP-IDF の UART ドライバを入れる(親の調査 1: 入れても `printf` の出力は出る)。実機でも UART のコマンドは有効(ADR-0005)。

### 決めること 4: ホストのキーのテスト

- 今の SDL のテスト(`test_sdl.cpp`)と同じく dummy のドライバで、`SDL_PushEvent` で作った Space の押下・解放のイベントを `pump()` に流し、イベントが渡ることを確かめる。
  dummy のドライバでイベントの待ち行列が使えるかは Step 2 で確かめる(使えなければ、キーからイベントへの変換を関数に分けてテストする)。

### 作業計画

親の計画(`docs/results/phase05.md` の 05a の表)のとおり。

| Step | 内容 | マージ条件 | 依存 |
|---|---|---|---|
| 1 | core: ボタンのイベント、チャタリングの除去、UART のコマンドの解釈、LED のインターフェース、確かめるための動き。単体テスト | 追加のみ(まだどこからも呼ばない) | — |
| 2 | ホスト: Space キー、LED の代わり(ログとタイトル)。テスト | 動作変更(ホストのデモの動き) | 1 |
| 3 | ファームウェア: 入力のタスク(UART のコマンド、BOOT)、LED の代わりのログ。`sim-test` で `btn press` を送り込む(QEMU の標準入力を FIFO に) | 動作変更 | 1 |
| 4(承認) | wurly200a が実機で BOOT を押してログを確かめる。設計書(05-display-input、03-software、08-build-test-ci)とガイド(`flash-and-try.md`)を更新 | 文書のみ | 3 |

- Step 2 と 3 はどちらも Step 1 だけに依存するので、Step 1 のマージ後に並べて出せる。
- 分割はしない(Step は 4 つで、別々に使える成果物は 1 つ)。

### 決めてほしいこと

1. ログの行の形(決めること 2)でよいですか?
2. LED のインターフェースを core に置く(決めること 1)でよいですか?

## 要約

配線を足さずに、3 ターゲットで同じボタンのイベントを受け取れるようにした(ホストの Space、QEMU の UART のコマンド `btn press` / `btn release`、実機の BOOT ボタン)。押すたびに LED の HAL で LED を反転し、LED の代わりにログ(ホストはウィンドウのタイトルにも)を出す。
チャタリングの除去と UART のコマンドの解釈は core にあり、ホストの単体テストで確かめる。QEMU では `sim-test` が UART から押下を送り込んで確かめる。wurly200a がホストの Space と実機の BOOT ボタンで確かめた。

## PR

| Step | PR | マージ条件 |
|---|---|---|
| prompt(親の Step 0 の承認と 05a の prompt) | #113 | 文書のみ |
| Step 0 | #114 | 文書のみ |
| Step 1 | #115 | 追加のみ(まだどこからも呼ばない) |
| Step 2 | #116 | 動作変更(ホストのデモの動き) |
| Step 3 | #117 | 動作変更 |
| Step 4(承認) | #118 | 文書のみ |

すべて wurly200a がマージ(2026-12-12)。Step 2 と 3 は、Step 1 のマージ後に main から並べて出した(積んでいない)。

## REQ 達成状況

| REQ | 結果状態 | 根拠 |
|---|---|---|
| [REQ-003](../requirements/REQ-003.md) | planned のまま(phase08) | このフェーズは入力の土台だけ(親の Addendum)。受け入れ基準の 2 つ目(チャタリング)と 3 つ目(UART・キーで同じ操作)に向けた部品とテストができた: `Req003_Debouncer.*`、`Req003_UartCommand.*`、`Req003_InputMessage.*`、`Req003_LedToggle.*`、`Req003_HostKey.*`(`logs/test.log`)、`sim-test`。「済み」にする操作は phase08 |

## 判断と理由

- ハードウェアに依存しない部分(イベントの型、チャタリングの除去、行のまとめ、コマンドの解釈、ログの行、`LedToggle`)は core に置いた。3 ターゲットで同じ動きとログになり、単体テストで確かめられる(wurly200a の同意、#114 のコメント)
- LED の HAL は core に置いた(表示の HAL は UI なので ui にあるが、LED は UI ではない。wurly200a の同意、#114 のコメント)
- チャタリングの除去は GPIO だけにかける。キーと UART のコマンドには揺れがない
- QEMU の UART への注入は標準入力の FIFO(親の Step 0 の調査 1)。QEMU の起動は 1 回のまま、画面の照合のあとに続けて確かめる
- QEMU では GPIO を読まない(読み値を確かめていないので、誤った押下を避ける)
- GPIO0 は内蔵のプルアップを有効にした(外付けのプルアップの有無は不明。ボタンの入力の普通の設定で、回避策ではない)
- Step 0 で決めたログの行に、`kyou-board input: ready (uart)` / `(uart, boot)` を足した(入力を始めたことと、読む出どころが分かる)
- 画面は変えない(画面への反映は phase08。スナップショットを変えずに済む)

## 設計書・文書の更新

- 更新: `docs/architecture/05-display-input.md`(入力の節、LED の節)、`03-software.md`(HAL の定義)、`08-build-test-ci.md`(シナリオテスト)、`docs/guide/flash-and-try.md`(ログの行、ボタンを押してみる)
- 未反映: なし

## 成果物の更新

- 更新: 設計書 PDF(入力と LED の節。Release は `m1`)、組み立て・試し方のガイド(`flash-and-try.md` に BOOT ボタンの試し方)
- 更新しなかったもの: README の先頭(できることの一覧)。外付けのボタン・LED ができる 05b でまとめて更新する(親の Step 0 の計画どおり)

## 新規提案 REQ

- なし

## 証拠

- 実機: `captures/phase05a-boot/2026-12-12-monitor.log`(git 管理外)。起動ログに `kyou-board input: ready (uart, boot)`。BOOT の押下・解放が 6 回ずつ交互で、`led:` は on・off が 3 回ずつ交互。二重の反応なし。wurly200a が「正しく反応している」と確認(会話、2026-12-12)
- ホスト: wurly200a が `scripts/run.sh run-host` で Space を 11 回押し、毎回 press → `led: on|off`(交互)→ release、二重の反応なし。ウィンドウのタイトルが `kyou-board (LED on|off)` に切り替わった(#116 のコメント、2026-12-12)
- QEMU: `scripts/run.sh sim-test` が `kyou-board input: button press (uart)` と `kyou-board led: on` を確かめる。送る行を `btn nothing` に変えると `FAIL (input)` になることを確かめた(#117)
- 単体テスト: `src/host/tests/test_input.cpp`(8 件)、`test_sdl.cpp` の `Req003_HostKey.*`(2 件)
- 出し直しに使うスクリプト: `scripts/tasks/probe-uart-qemu.sh`、`scripts/probe/uart-qemu/`(親の Step 0)

## 問題・学び

- ホストの確かめを頼んだとき、作業ディレクトリが別の Step のブランチ(#117)のままで、wurly200a が古い動きの `run-host` を試すことになった。起動の行に `Space = button` がないことで気づき、#116 のブランチに切り替えて試し直してもらった。
  人に PR の動きを試してもらう前に、作業ディレクトリをその PR のブランチにしておく
- dummy の SDL のドライバでも、`SDL_PushEvent` で作ったイベントを `SDL_PollEvent` で受け取れた(Step 0 で残っていた点)

### ハーネスの観点

- PR: 7 本(prompt、Step 0〜4、close)。最大の差分 +284 行(#115、半分ほどがテスト)。積んだ段数の最大 0
- マージ待ちで止まった回数: 5 回(prompt、Step 0、Step 1、Step 2・3、Step 4)。長かったもの: なし
- 承認ゲート以外で人の介入が必要だった場面: ホストの Space とウィンドウのタイトルの確認(画面のある環境が要る)、実機の BOOT ボタンを押すこと
- 手順書どおりにいかなかった箇所: なし
- ハーネスに反映したこと: なし
- 反映しなかった改善候補: 上の「人に試してもらう前にブランチを切り替える」は、エージェントの作業の注意で、手順書に足すほどではないと判断した

## 次フェーズへの申し送り

- phase05b(外付けのボタンと LED、[REQ-107](../requirements/REQ-107.md)): ピンは ESP32 の上側のピン列(GPIO4・18・19・21)から、ブレッドボードの a4〜f9 のあたりに置けるものを Step 0 で提案する(親の Addendum)。抵抗は手元に 330 Ω・470 Ω・750 Ω・1 kΩ がある
- 外付けのボタンは、今の BOOT と同じ `Debouncer` と入力のタスクで読める(`src/firmware/main/input.cpp` に GPIO を足す)。LED は `LogLed` の代わりに GPIO の `Led` を作る(ログも出し続けるかは 05b で決める)
- 回路図に部品を足したら `scripts/run.sh schematic` で画像とガイドの接続表を書き直す。接続表の生成(`scripts/lib/wiring_table.py`)は今は J1 だけなので広げる(phase04c の申し送り)
