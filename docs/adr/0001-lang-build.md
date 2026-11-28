---
id: ADR-0001
title: 言語・フレームワーク・ビルド環境
status: accepted
date: 2026-11-28
reqs: [REQ-101, REQ-103, REQ-109]
supersedes:
---

## 背景

ファームウェアとホスト実行の両方を書く言語・フレームワーク、ビルド環境を決める必要があった。

## 選択肢

1. C++ + ESP-IDF 5.5 — Espressif 公式、QEMU・esp_lcd・LVGL 連携が揃う / 書き味は低め
2. Rust(esp-idf-hal / no_std) — 安全性は高い / QEMU・LVGL 周りの実績が少ない
3. Arduino / PlatformIO — 手軽 / 構成の自由度と CI での再現性が低い

## 決定

C++(ESP-IDF 5.5)。ビルドは Docker のビルダーコンテナ `ghcr.io/wurly200a/builder-esp32/esp-idf-v5.5` を手元と CI で共用する。

## 理由と影響

既存の知見(ネイティブ層を C++ で書き、ホストと実機で共通化する構成)をそのまま活かせる。イメージを変える場合は BUILDER_IMAGE(.env.local と ci.yml)を変更する。
