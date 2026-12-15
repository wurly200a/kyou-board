---
reqs: [REQ-107, REQ-113, REQ-114]
state: agreed
---

# 配線(ブレッドボード上の配置)の確認の記録

> 電気的な接続の正は KiCad の回路図(`kicad/`, ADR-0009)。
> 穴の位置の正は [`breadboard.toml`](breadboard.toml)(図は `docs/images/breadboard/kyou-board.svg`。ADR-0019)。
> 配置と回路図が一致しているかは、CI の `schematic-check` が確かめる。
> この文書は、写真と、人が実物で確かめたことの記録の置き場。穴の位置の一覧はここに重ねて書かない。

## 写真

| 写真 | 内容 |
|---|---|
| `photos/2026-12-15-01-notify-morning.jpg` | 今の配置で、当日の朝の知らせ(「今日」の行の反転の帯、LED が点いた瞬間。phase08b) |
| `photos/2026-12-15-02-done-morning.jpg` | 同じ配置で、SW1 を押して「済み」にした状態(LED は消えている) |
| `photos/2026-12-13-01-reminder-screen.jpg` | 今の配置で、OLED にリマインダーの画面(今日・明日の品目)を出した状態(phase08a) |
| `photos/2026-12-12-02-two-buttons.jpg` | 全体。タクトスイッチを 2 個にし、LED を下側に移した状態(phase05b Step 6。今の配置)。動作中で、LED は消えている |
| `photos/2026-12-12-04-two-buttons-led-on.jpg` | 同じ配置で動作中、ボタンを押して LED が点いた状態 |
| `photos/2026-12-12-03-two-buttons-without-esp32.jpg` | 同じ配置で、ESP32 と OLED を外した状態 |
| `photos/2026-12-12-01-button-led.jpg` | 全体。タクトスイッチ 1 個・LED・抵抗を足した状態(phase05b Step 4。前の配置) |
| `photos/2026-11-28-01-assembled.jpg` | 全体。OLED だけの状態 |
| `photos/2026-11-28-02-without-esp32.jpg` | ESP32 を外した状態 |
| `photos/2026-11-28-03-wires-only.jpg` | 線だけの状態 |
| `photos/2026-11-29-01-oled-placeholder.jpg` | OLED に仮の画面を出した状態 |

写真は位置情報などのメタデータを消してから置く(2026-12-12 の写真は HEIC から JPEG にして消した)。

## 部品

| 部品 | 型番など | 備考 |
|---|---|---|
| MCU ボード | ESP32-DevKitC-VE(ESP32-WROVER-E) | ボード上の LED は電源表示のみ(GPIO 制御不可)。BOOT ボタン = GPIO0 |
| 表示 | 0.96" 128×64 OLED, I2C, SSD1315 | 3〜5V。SSD1306 互換ドライバで動く。I2C アドレスは **0x3C**(phase03 の実機の I2C スキャンで確認) |
| ブレッドボード | サンハヤト SAD-101 | 30 列 × a〜f / g〜l、下部に電源レール 2 段 |
| タクトスイッチ | 4 本足(ブレッドボードで 4 段 × 3 列)2 個 | SW1 = GPIO21、SW2 = GPIO19(ADR-0020) |
| LED | 赤 | GPIO32 → LED → 470 Ω → GND(ADR-0020) |
| 抵抗 | 470 Ω | 立てて挿す |

## 確かめたこと

### 2026-11-28: OLED と電源の配線(wurly200a)

- ESP32 のピン列、OLED の 4 本、溝またぎの 2 本、レールへの線を、写真と実物で確かめた。
- 訂正: ESP32 の上側ピン列は d 段ではなく c 段(wurly200a の確認、会話、2026-12-12)。

### 2026-12-12: ボタン・LED・抵抗(phase05b Step 4、wurly200a)

- タクトスイッチの 4 本の足のうち、中でつながっている 2 本の組を、wurly200a がテスターで確かめた。
  つながっている 2 本を同じ列(5 列、7 列)に置いた。
- 配置図(Step 3 の時点)を見て組んだ。図と違えたのは次の 3 点で、どれも `breadboard.toml` を実物に合わせて直した。
  - タクトスイッチを 1 列右(4・6 列 → 5・7 列)。2〜4 列の線が短すぎて、手持ちの線を挿しにくかったため(wurly200a、会話)。
    合わせて、抵抗を b8–b5、GND の線を a5–a2、ボタンの線を a7–a17 にした。回路は同じ。
  - LED を d 段から c 段(c8・c9)へ。d 段では ESP32 のアンテナと当たるため(wurly200a、会話)。列は同じなので回路は同じ。
  - 線の色: GND の線はオレンジ、ボタンと LED の線は茶(図の予定は黒・青・緑)。
- エージェントが main のファームウェア(#125 以降)を書き込み、wurly200a が外付けのボタンを押して、押すたびに LED が点く・消えるのを目で確かめた。
  - シリアルのログ: `kyou-board input: ready (uart, boot, button gpio21; led gpio19)` のあと、
    `button press (button)` と `button release (button)` が 14 回ずつ、`led: on` と `led: off` が交互に 7 回ずつ。
    取りこぼしやチャタリングの行はなかった。証拠: `captures/phase05b-wiring/2026-12-12-monitor.log`。
  - OLED は前と同じく 0x3C で見つかり、画面も出た(写真)。

### 2026-12-12: タクトスイッチを 2 個に、LED を下側へ(phase05b Step 6・7、wurly200a)

- 2 個目のタクトスイッチを足すため、エージェントが案を図にし、wurly200a が組み直した([REQ-114](../requirements/REQ-114.md)、ADR-0020)。
  案から変えたのは次の 2 点で、どちらも `breadboard.toml` を実物に合わせた。
  - SW2 → GPIO19 の 2 本目の線: 案の d9–d19 を b9–b19 に(LED が下に移って b 段が空いたため)
  - LED: 案の i9・i10 を l9・l10 に
- 上側の 3 列の溝またぎの線(f3–g3)は使っていないので外した(wurly200a)。2 列の溝またぎの線(f2–g2)は、タクトスイッチの GND に使っている。
- エージェントが新しいファームウェア(SW2 = GPIO19、LED = GPIO32)を書き込み、wurly200a が 2 個のボタンで LED が点く・消えるのを目で確かめた。
  - シリアルのログ: `kyou-board input: ready (uart, boot, button gpio21, button2 gpio19; led gpio32)` のあと、
    `(button)` の押下・離しが 12 回ずつ、`(button2)` が 8 回ずつ。`led: on` と `led: off` が、どちらのボタンの押下でも交互に 10 回ずつ。
    起動直後に押していないイベントはなく、取りこぼしやチャタリングの行もなかった。証拠: `captures/phase05b-wiring/2026-12-12-monitor-two-buttons.log`。
  - LED が点いたので、LED の向き(長い足が l9)も確かめられた。GPIO32 も出力として動いた(ADR-0020)。

## 電源レールの区画

- 黒線(GND)段は全長で連続している **(推定: 印刷線から)**
- 赤線(3V3)段は 14〜17 列付近で左右に分かれている **(推定: 印刷線から)**
- ESP32 の 3V3 は左区画に入っているため、**3V3 が取れるのは左区画(1〜14 列)と上側ブロック 3 列**

## 空き

- GPIO4・18(上側のピン列)は空けてある(phase05b Step 0)
- 下側ブロック g〜j 段(12〜30 列は ESP32 下側ピンと同じ列)
- GND: レール上段のどこでも、上側 2 列、ESP32 GND ピン列(上 12・18 列、下 25 列)

## 不明・未確認

- 電源レールの区画の切れ目(実測未確認)
- OLED のモジュール上のプルアップ抵抗の有無
- OLED のピンの段(h 段のあたり。推定)
