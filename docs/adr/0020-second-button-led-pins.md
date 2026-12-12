---
id: ADR-0020
title: 2 個目のボタンは GPIO19、LED は GPIO32 に移す
status: accepted
date: 2026-12-12
reqs: [REQ-107, REQ-114]
supersedes: ADR-0018
---

## 背景

外付けのタクトスイッチを 2 個にする([REQ-114](../requirements/REQ-114.md)、`docs/prompts/phase05b.md` の 2 つ目の Addendum)。
ADR-0018 では、ボタン(SW1)= GPIO21、LED = GPIO19 にし、上側のピン列で残る GPIO4・18 を空けていた。

上側のブロック(a〜f 段の 1〜11 列)は、SW1・LED・抵抗と線でほぼ埋まっていて、2 個目のスイッチと線を足すと線が重なる。
エージェントが SW2 を足す案を図にしたところ、wurly200a が「しっくりこない」とし、LED を下側のブロック(9〜11 列の j〜l 段のあたり)に移す案を出した。
LED のピンは、下側のピン列(k 段)から選び直すことになる。

下側のピン列(12〜30 列)のうち、ADR-0018 の「避けるピン」に当たらず、出力に使えるもの:
18 列 = GPIO32、19 列 = GPIO33、20 列 = GPIO25、21 列 = GPIO26、22 列 = GPIO27、23 列 = GPIO14。
14〜17 列(VP = GPIO36、VN = GPIO39、GPIO34、35)は入力専用、24 列の GPIO12 は起動の設定に関わる。

## 選択肢

1. SW2 = GPIO18 か GPIO4(空けておいたピン)、LED = GPIO19 のまま — LED を上側に残すので、上側の線が重なる
2. SW2 = GPIO19(LED が空けたピン)、LED = 下側でいちばん近い出力のピン GPIO32 — 上側はボタン 2 個だけになり、GPIO4・18 は空けたまま

## 決定

2 にする(wurly200a の判断、会話、2026-12-12。配置を組み直して写真で確かめた。`docs/prompts/phase05b.md` の 2 つ目の Addendum、#130)。

- SW1: GPIO21 と GND の間(ADR-0018 と同じ)。出どころ `button`
- **SW2: GPIO19 と GND の間**。内蔵プルアップで、押すと Low。外付けの抵抗なし。出どころ `button2`
- **LED: GPIO32 → LED → 470 Ω → GND**。High で点灯
- GPIO4・18 は空けたまま

## 理由と影響

- GPIO32 は RTC GPIO で、WROVER-E の中で使われていない。ESP32 では 32 kHz の水晶の端子にもなるが、ファームウェアは外付けの水晶を使わない(既定の内蔵の RC)ので、GPIO として使える(`build/firmware/sdkconfig` は `CONFIG_RTC_CLK_SRC_INT_RC=y`。Step 7 の実機で確かめる)。
- GPIO19 を出力から入力に変えたので、ADR-0018 のファームウェアを組み直した基板に書き込むと、SW2 を押したときに出力が GND に直結する。新しいファームウェアより前の版を、組み直した基板に書き込まない。
- 配置は `docs/hw/breadboard.toml`(ADR-0019)、写真と確かめた記録は `docs/hw/wiring.md`。
