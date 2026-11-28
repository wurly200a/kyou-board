---
id: ADR-0008
title: 設計書の PDF 化は pandoc(別コンテナ)
status: accepted
date: 2026-11-28
reqs: [REQ-108]
supersedes:
---

## 背景

アーキテクチャ設計書を PDF にする手段を決める必要があった。

## 選択肢

1. pandoc + LaTeX(日本語フォント)— 実績多い / イメージが大きい
2. pandoc + HTML → PDF(Chromium 等)— CSS で整えやすい
3. Typst 等 — 速い / 日本語・Markdown 連携は要確認

## 決定

pandoc を使う。ビルダーイメージには入れず、文書用の別コンテナで実行する(run.sh の doc タスク)。PDF エンジンは phase02 で決める。

## 理由と影響

ファームウェアのビルダーと文書のビルダーを分けることで、互いの更新が影響しない。
