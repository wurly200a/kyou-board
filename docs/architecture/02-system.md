---
reqs: [REQ-101, REQ-102, REQ-103]
state: agreed
---

# 3. システム構成

同じソースから 3 つのターゲットを作る(ADR-0002)。

| ターゲット | 用途 | 表示 | 入力 | ネットワーク | 保存 |
|---|---|---|---|---|---|
| ホスト(Linux + SDL) | UI の反復開発、単体テスト | SDL ウィンドウ | キーボード | ホストのソケット | ファイル |
| QEMU(ESP32) | 統合確認、CI | 仮想 RGB パネル(RGB565) | UART コマンド注入 | open_eth | エミュレートされたフラッシュ |
| 実機(ESP32-DevKitC-VE) | 最終確認 | SSD1315 OLED(I2C) | タクトスイッチ / BOOT | Wi-Fi | フラッシュ |

![3 ターゲットの層](../images/architecture/system.svg){width=100%}
