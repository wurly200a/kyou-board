# Phase 05a 結果: 入力のイベントと LED の HAL(配線なし)

- 期間: 2026-12-12 〜
- prompt: `docs/prompts/phase05a.md`(Addendum の有無: なし)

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
