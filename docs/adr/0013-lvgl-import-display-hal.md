---
id: ADR-0013
title: LVGL 9.6.0 の取り込み方と、表示の HAL を「1bit のフレームの出力先」にする
status: accepted
date: 2026-11-29
reqs: [REQ-101, REQ-111]
supersedes:
---

## 背景

ADR-0003 で UI を LVGL v9(128×64 の白黒)にした。phase03 で、LVGL をどう取り込むか(版、ホストとファームウェアでの取得方法、設定)と、
ADR-0002 の表示の HAL の形を決める必要があった。調査は `docs/results/phase03.md`「Step 0 の結果」。

## 選択肢

取り込み方:
1. ファームウェアは ESP-IDF の component manager、ホストは CMake の FetchContent(タグの tarball 111MB)— 各ビルド系の普通のやり方 / 版を 2 か所に書く
2. git submodule を両方で使う — ソースが 1 つ / clone が重い(shallow でも 515MB)
3. ホストもファームウェアの `managed_components` を使う — 取得が 1 回 / ホストのビルドがファームウェアの構成に依存する

表示の HAL:
1. 「128×64 の 1bit のフレームを受け取る出力先」を HAL にし、LVGL との接続(I1 の表示、flush)は共通コードにする — 全ターゲットで描画の経路が同じ / 部分更新はしない(1KB なので全体で足りる)
2. LVGL の表示ドライバ(SDL ドライバなど)をターゲットごとに使う — 既製品を使える / ターゲットごとに描画の経路が変わり、スナップショットと実機の画面が一致する保証がない

## 決定

- LVGL は **9.6.0**(MIT)に固定する。ホストは FetchContent で GitHub のタグの tarball を URL と SHA256 で固定して取る(`ui/CMakeLists.txt`)。
  ファームウェアは component manager で同じ版を取る(phase03 Step 4)。設定は `ui/lv_conf.h` の 1 つを共有する
- 表示の HAL は `kyou::ui::DisplaySink::present(const Frame&)`。`Frame` は 128×64 の 1bit(行ごとに 16 バイト、MSB が左、1 = 点灯)。
  LVGL の表示は I1 で作り、画面全体を 1 枚のバッファ(1KB)に描いて、flush で `present()` に渡す(`ui/src/lvgl_display.cpp`)
- LVGL を使うコードは `ui/` に置く(`core/` は LVGL に依存させない)

## 理由と影響

- 全ターゲットで同じ 1bit のフレームが HAL に渡るので、ホストのスナップショット・QEMU の画面・実機の OLED が画素単位で一致する(QEMU では sim-test で比べる)
- 版を上げるときは `ui/CMakeLists.txt`(版と SHA256)とファームウェアの `idf_component.yml` を同時に変え、スナップショットの差を確かめる
- LVGL 9.6 の CMake は、設定ファイルを `LV_BUILD_CONF_PATH` で受け取り、examples・demos・ThorVG を既定でビルドする(`CONFIG_LV_BUILD_EXAMPLES` などで止める)。
  `lv_conf.h` の include guard は `LV_CONF_H` にする(LVGL がこの名前で読めたかを確かめる)
