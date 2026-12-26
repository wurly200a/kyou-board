---
reqs: [REQ-107, REQ-112, REQ-113, REQ-114, REQ-115]
state: draft
---

# 5. ハードウェア構成

## 部品

| 部品 | 型番 | 接続 |
|---|---|---|
| MCU ボード | ESP32-DevKitC-VE(ESP32-WROVER-E。チップ ESP32-D0WD-V3 rev v3.1、フラッシュ 8MB) | USB(CP2102N、`cp210x`)で PC へ。書き込み・シリアルログ |
| 表示 | 0.96" 128×64 OLED(SSD1315) | I2C: SCL = GPIO22, SDA = GPIO23(アドレス 0x3C)。回路図では J1(`OLED_I2C_4pin`。ピン 1 GND, 2 VCC, 3 SCL, 4 SDA) |
| 入力 | タクトスイッチ(4 本足)2 個 / ボード上 BOOT(GPIO0) | SW1: GPIO21 と GND の間、SW2: GPIO19 と GND の間。内蔵プルアップで、押すと Low(ADR-0020) |
| 出力 | LED(赤)と抵抗 470 Ω | GPIO32 → LED → 470 Ω → GND。High で点灯。回路図では D1・R1(ADR-0020) |

## 正とする情報

- 電気的な接続: KiCad 回路図 `docs/hw/kicad/kyou-board.kicad_sch`(ADR-0009。OLED は phase04b、ボタン・LED は phase05b)。CI で ERC を通す(`scripts/run.sh erc`、ADR-0016)。
  画像は下の「回路図」。
- ブレッドボード上の配置: `docs/hw/breadboard.toml`(穴の位置・線。ADR-0019)。図は下の「ブレッドボードの配置」。写真と、人が確かめた記録は `docs/hw/wiring.md`。
- ガイドの接続表(`docs/guide/assemble.md`「接続の表」)は、回路図のネットリストから `scripts/run.sh schematic` が作る。CI の `schematic-check` が回路図と同じかを確かめる。

## 回路図

KiCad の回路図(`docs/hw/kicad/kyou-board.kicad_sch`)から生成した画像(`docs/images/schematic/kyou-board.svg`)。
`scripts/run.sh schematic` が書き直し、CI の `schematic-check` が今の回路図と同じかを確かめる(ADR-0017)。

![回路図(OLED、ボタン 2 個、LED)](../images/schematic/kyou-board.svg){width=100%}

## ブレッドボードの配置

配置のテキスト(`docs/hw/breadboard.toml`)から生成した図(`docs/images/breadboard/kyou-board.svg`。ADR-0019、[REQ-113](../requirements/REQ-113.md))。
`scripts/run.sh schematic` が書き直し、CI の `schematic-check` が、図が今の配置と同じか、配置から求めたつながりが回路図のネットリストと同じかを確かめる。
破線はまだ組んでいないもの(予定)。今の部品と線は、すべて組んで確かめた(2026-12-12、`docs/hw/wiring.md`)。

![ブレッドボードの配置](../images/breadboard/kyou-board.svg){width=100%}

## 筐体

ブレッドボード(SAD-101)ごと収める 3D プリントの筐体([REQ-115](../requirements/REQ-115.md)、ADR-0030)。形は `enclosure/` の build123d のコードと、寸法のテキスト `enclosure/parts.toml` から作る。
部品の位置は `docs/hw/breadboard.toml` の穴から計算する。寸法の値にはすべて出どころ(`datasheet:` / `measured:` / `estimate:` / `design:`)が付く。

![筐体の分解図(蓋を持ち上げた状態)](../images/enclosure/case-exploded.svg){width=70%}

| 部品 | 数 | 役目 | 印刷 |
|---|---|---|---|
| 底(`tray`) | 1 | ブレッドボードを入れる。床から立てた規制で位置を決める。右の壁に USB の口、背面にだるま穴、ブレッドボードの下の四隅に磁石の穴 | 背面を下。サポートなし |
| 蓋(`lid`) | 1 | ふちを底の壁の内側に差し込み、ふちのツメを壁の穴にはめて留める。裏の足でブレッドボードの上面の縁を押さえる | 表を下。サポートなし |
| スタンド(`stand`) | 1 | 机に置く台。壁のネジと同じ形の突起に、底のだるま穴を掛ける | 別に印刷。サポートあり(突起が横に出る) |
| 詰め物(`spacer`) | 4 | 磁石の穴で、磁石の上の空きを埋める。真ん中の穴に鉄の先を差すと、磁石を取り出せる | サポートなし。底・蓋と一緒に印刷できる |

- 外形は約 90 × 61 × 26 mm(横 × 縦 × 厚み)。印刷は Bambu Lab A1 mini と PLA で、スライサーの既定の設定で確かめた(phase10 Step 3)
- 蓋の開口: OLED の窓は、上と下が 45° の斜めの羽根(漏斗の形)で、上下に 45° 傾けて見ても表示が欠けない。右は LED との間の仕切りで閉じる。ほかに LED の穴と、ESP32 のシールドの上のスリット(熱を逃がす)
- ボタン: 蓋と一体の板ばね(片持ちのはり)の裏の突起で、SW1・SW2 と ESP32 のボードの BOOT を押す。EN(リセット)の上は塞ぐ
- 置き方: 壁のネジの頭にだるま穴で掛ける、背面の磁石(10 × 10 × 1.2 mm の板の磁石を 4 枚)で鉄の面に付ける、スタンドに載せる、の 3 つ
- 形の確かめ: `scripts/run.sh enclosure-check`(pytest)が、筐体と中の部品(簡単な形)が重ならないこと、ボタンの突起が届くこと、窓から表示が見えることなどを確かめる。見た目は数方向の線画の SVG(`docs/images/enclosure/`)で、作り直したものとコミット済みのものが同じかも比べる

## 制約

- ボード上の LED は電源表示用で GPIO 制御できない。
- 上側のピン列の GPIO4・18 は空けてある(ADR-0020)。
- GPIO19 は ADR-0018 では LED の出力だった。組み直した基板に、ADR-0020 より前のファームウェアを書き込まない(SW2 を押すと出力が GND に直結する)。
- GPIO0 は起動モードに関わる(押したまま電源投入で書き込みモード)。書き込み時は USB-UART の DTR/RTS で自動的に切り替わる(phase01b で確認)。
- フラッシュは 8MB だが、ファームウェアの設定は 4MB(M2 の OTA で見直す。保存は NVS で足りた。ADR-0011、ADR-0028)。
- ブレッドボードの 3V3 レールは左右に分かれており、3V3 は左区画のみ(推定)。
