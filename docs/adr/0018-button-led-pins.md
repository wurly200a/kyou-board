---
id: ADR-0018
title: 外付けのボタンは GPIO21、LED は GPIO19 にする
status: superseded
date: 2026-12-12
reqs: [REQ-107]
supersedes:
---

## 背景

ブレッドボードに外付けのタクトスイッチと LED を足す([REQ-107](../requirements/REQ-107.md)、phase05b)。
wurly200a の希望で、部品はブレッドボードの a4〜f9 のあたりに置き、ESP32 の上側のピン列(20〜38 ピン側、c 段)のピンを使う(`docs/prompts/phase05.md` の Addendum、#112 のコメント)。

ESP32 のピンの制約(Espressif の DevKitC の User Guide「Header Block」、ESP-IDF v5.5 の GPIO の「GPIO Summary」。`docs/results/phase05.md` の調査 2):

| 避けるピン | 理由 |
|---|---|
| 0、2、5、12、15 | 起動モードに関わる(strapping pins) |
| 34〜39 | 入力専用で、内蔵のプルアップ・プルダウンがない |
| 6〜11 | 内蔵のフラッシュ |
| 16、17 | WROVER のボードでは内部で使う |
| 1、3 | UART0(書き込み・ログ・UART のコマンド) |
| 22、23 | OLED の I2C |

上側のピン列で残るのは GPIO4(24 列)、18(20 列)、19(19 列)、21(17 列)。

## 選択肢

1. ボタン = GPIO4、LED = GPIO21 — GPIO4 は候補でただ 1 つの RTC GPIO で、M2 の電池駆動でディープスリープから起こせる / ボタンの線が長い(a4〜f9 から 24 列まで)
2. ボタン = GPIO21、LED = GPIO19 — a4〜f9 にいちばん近い 2 本で、線が短い / ボタンでディープスリープから起こせない

## 決定

2 にする(wurly200a の判断、会話、2026-12-12。wurly200a が #124 をマージ)。

- ボタン: GPIO21 と GND の間。内蔵プルアップで、押すと Low。外付けの抵抗なし
- LED: GPIO19 → LED → 470 Ω → GND。High で点灯(赤の LED で約 2.8 mA、推定)
- GPIO4・18 は、あとでボタン・LED を足すときのために空けておく

## 理由と影響

- M1 はブレッドボードの試作機で、組みやすさを優先した。ボタンでディープスリープから起こすことは、M2(基板)でピンを選び直すときに考える(RTC GPIO の 4・25〜27・32・33 など)。
- 配置は `docs/results/phase05b.md` の決めること 2(配線後は `docs/hw/wiring.md`)。
