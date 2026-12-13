---
reqs: [REQ-001, REQ-003, REQ-111]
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

## 入力(ADR-0005)

- 入力は「ボタンのイベント」(`kyou::ButtonEvent`: 押下 / 解放と、出どころ)として上げる。型と、ハードウェアに依存しない処理は core の `kyou/input.hpp` にある(phase05a)。
- 入力の出どころ:

| ターゲット | 入力 | 読み方 | 場所 |
|---|---|---|---|
| ホスト | Space キー(Esc は終了) | SDL のイベントループ(`SdlDisplay::pump()`)。キーの自動の繰り返しは無視 | `src/host/display_sdl.*` |
| QEMU | UART0 のコマンド `btn press` / `btn release` | 入力のタスクが 10 ms ごとに UART0 を待たずに読み、行にまとめる(`LineBuffer`、`parse_button_command`)。知らない行には `kyou-board uart: unknown command '...'` | `src/firmware/main/input.*` |
| 実機 | BOOT ボタン(GPIO0)と外付けのタクトスイッチ 2 個(SW1 = GPIO21 は `button`、SW2 = GPIO19 は `button2`。ADR-0020)。どちらも内蔵プルアップで、押すと Low。UART0 のコマンドも | 同じタスクで GPIO も読む(ボタンごとにチャタリングの除去)。QEMU では GPIO を読まない | `src/firmware/main/input.*` |

- チャタリングの除去(`Debouncer`)は GPIO だけにかける: 10 ms ごとに読み、今と違う値が 3 回続いたら変化とみなす(30 ms)。キーと UART のコマンドは揺れがないので、そのままイベントにする。
- UART0 はログと同じポート。ESP-IDF の UART のドライバを入れても `printf` の出力はそのまま出る(phase05 Step 0 の調査 1)。
- イベントごとにログの行を出す(3 ターゲットで同じ形): `kyou-board input: button press (key|uart|boot)`、`kyou-board input: button release (...)`。
  ファームウェアは入力を始めるときに `kyou-board input: ready (uart)`(実機では `(uart, boot, button gpio21, button2 gpio19; led gpio32)`)を出す。

## LED

- LED の HAL は `kyou::Led`(core の `kyou/led.hpp`。点ける・消すだけ)。
- 実機は外付けの LED(GPIO32 → LED → 470 Ω → GND、High で点灯。ADR-0020)を `GpioLed` で動かし、ログ `kyou-board led: on` / `off` も出す。QEMU は `LogLed` でログだけ、ホストは `TitleLed` でログとウィンドウのタイトル `kyou-board (LED on|off)` に出す。
- 確かめるための動き(`LedToggle`): ボタンの押下のたびに LED を反転する。画面は変えない(画面への反映は phase08)。
- 2026-12-12 に、ホストの Space(wurly200a、#116)と実機の BOOT ボタン(wurly200a。6 回押して 6 回の押下・解放と交互の on/off、二重の反応なし)で確かめた。
- 2026-12-12 に、実機の外付けのボタンと LED で確かめた(wurly200a。14 回押して 14 回の押下・解放、LED が交互に点いて消えた、二重の反応なし。`docs/hw/wiring.md`、phase05b)。

## 未確定

- 画面レイアウトとフォント(日本語の扱い)— phase08。phase03 の画面は確認用の仮の画面
