---
reqs: [REQ-107, REQ-112]
state: draft
---

# 5. ハードウェア構成

## 部品

| 部品 | 型番 | 接続 |
|---|---|---|
| MCU ボード | ESP32-DevKitC-VE(ESP32-WROVER-E。チップ ESP32-D0WD-V3 rev v3.1、フラッシュ 8MB) | USB(CP2102N、`cp210x`)で PC へ。書き込み・シリアルログ |
| 表示 | 0.96" 128×64 OLED(SSD1315) | I2C: SCL = GPIO22, SDA = GPIO23(アドレス 0x3C)。回路図では J1(`OLED_I2C_4pin`。ピン 1 GND, 2 VCC, 3 SCL, 4 SDA) |
| 入力 | タクトスイッチ(未配線)/ ボード上 BOOT(GPIO0) | phase05 で決定 |
| 出力 | LED(未配置) | phase05 で決定 |

## 正とする情報

- 電気的な接続: KiCad 回路図 `docs/hw/kicad/kyou-board.kicad_sch`(ADR-0009。OLED は phase04b、ボタン・LED は phase05b)。CI で ERC を通す(`scripts/run.sh erc`、ADR-0016)。
  画像は下の「回路図」。
- ブレッドボード上の配置: `docs/hw/wiring.md`。
- ガイドの接続表(`docs/guide/assemble.md`「接続の表」)は、回路図のネットリストから `scripts/run.sh schematic` が作る。CI の `schematic-check` が回路図と同じかを確かめる。

## 回路図

KiCad の回路図(`docs/hw/kicad/kyou-board.kicad_sch`)から生成した画像(`docs/images/schematic/kyou-board.svg`)。
`scripts/run.sh schematic` が書き直し、CI の `schematic-check` が今の回路図と同じかを確かめる(ADR-0017)。

![回路図(OLED、ボタン、LED)](../images/schematic/kyou-board.svg){width=100%}

## 制約

- ボード上の LED は電源表示用で GPIO 制御できない。
- GPIO0 は起動モードに関わる(押したまま電源投入で書き込みモード)。書き込み時は USB-UART の DTR/RTS で自動的に切り替わる(phase01b で確認)。
- フラッシュは 8MB だが、ファームウェアの設定は 4MB(phase09 で見直す。ADR-0011)。
- ブレッドボードの 3V3 レールは左右に分かれており、3V3 は左区画のみ(推定)。
