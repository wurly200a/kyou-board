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

![仮の画面(phase03。ホストで描画、128×64 を 4 倍)](../images/screens/placeholder.png){width=50%}

## 入力(ADR-0005)

- 入力は「ボタンイベント」として HAL から上げる(押下 / 解放、チャタリング除去は HAL 側)。
- 実機: GPIO、ホスト: キーボード、QEMU: UART コマンド(例: `btn press`)。

## 未確定

- 画面レイアウトとフォント(日本語の扱い)— phase08。phase03 の画面は確認用の仮の画面
