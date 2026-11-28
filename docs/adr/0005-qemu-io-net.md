---
id: ADR-0005
title: QEMU での入力とネットワーク
status: accepted
date: 2026-11-28
reqs: [REQ-003, REQ-005, REQ-102]
supersedes:
---

## 背景

QEMU では GPIO 入力や Wi-Fi が使えない。

## 選択肢

1. UART コマンドで入力イベントを注入 — 自動テストしやすい
2. GPIO エミュレーションを拡張 — 実機に近い / QEMU 改造が必要

## 決定

入力は UART コマンド(例: `btn press`)で注入し、HAL の入力イベントとして扱う。ネットワークは QEMU の open_eth(エミュレートされた Ethernet)を使い、アプリからは esp_netif 経由で Wi-Fi と区別しない。

## 理由と影響

UART コマンドはテスト用インターフェースとして実機でも有効にできる(シナリオテストに使える)。
