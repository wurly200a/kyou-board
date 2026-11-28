---
id: ADR-0009
title: 回路図を電気的な接続の正とする
status: accepted
date: 2026-11-28
reqs: [REQ-107, REQ-112]
supersedes:
---

## 背景

配線の情報が wiring.md(表)と回路図の 2 か所に存在しうる。

## 選択肢

1. 回路図を正 — ERC で検証でき、基板化(M2)にそのまま使える
2. wiring.md を正 — 手軽 / 検証できない

## 決定

KiCad の回路図(docs/hw/kicad/)を電気的な接続の正とする。wiring.md はブレッドボード上の物理的な配置の記録とし、食い違ったら回路図が正。

## 理由と影響

M2 の JLCPCB 基板はこの回路図から起こす。ERC と回路図の PDF/SVG 出力は CI で行う。
