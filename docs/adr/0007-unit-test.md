---
id: ADR-0007
title: ホスト単体テストは GoogleTest
status: accepted
date: 2026-11-28
reqs: [REQ-101, REQ-004]
supersedes:
---

## 背景

ホストでの単体テストの枠組みを決める必要があった。

## 選択肢

1. GoogleTest — 標準的、情報が多い
2. Catch2 / doctest — 軽い
3. Unity(ESP-IDF 同梱)— 実機でも動く / C 寄り

## 決定

ホストの単体テストは GoogleTest。テスト名に REQ ID を含める(例: `Req004_NthWeekday`)。

## 理由と影響

実機上のテストが必要になったら Unity を併用する。
