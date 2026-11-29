---
id: ADR-0014
title: ホスト用のビルドは、ビルダーに SDL2 の開発用パッケージを足した派生イメージを実行時に作って使う
status: accepted
date: 2026-11-29
reqs: [REQ-101, REQ-109]
supersedes:
---

## 背景

ホストの SDL ウィンドウ([REQ-101](../requirements/REQ-101.md))には SDL2 の開発用パッケージ(ヘッダ・pkg-config)が要る。
ビルダー(ADR-0010 の `esp-idf-v5.5-qemu`)には実行時ライブラリはあるが、開発用パッケージはない(`docs/results/phase03.md` 調査 1)。
ADR-0010 の「理由と影響」には「SDL2 が必要になったら同じイメージに足す(新しいタグ)」とあった。

## 選択肢

1. ビルダーの新しいタグ(builder-esp32 のリポジトリで作って ghcr に公開)— CI はそのまま / 外のリポジトリでの作業と公開が要る
2. このリポジトリの Dockerfile から、実行時に派生イメージを作る(phase02 の文書用イメージと同じ形)— 外の作業が要らない / CI で毎回作る時間がかかる

## 決定

2 にする(人の判断、2026-11-29。phase03 Step 0 の推奨は 1 だったが撤回)。
`docker/builder-host/Dockerfile`(`FROM $BUILDER_IMAGE` + `libsdl2-dev`)を、`scripts/lib/builder.sh` の `in_host_builder` が毎回 `docker build` し、
ホスト用のタスク(`build-host`・`run-host`・`test`)はその中で動かす。ファームウェア・QEMU は今のビルダーのまま。
ADR-0010 の「SDL2 は同じイメージに足す(新しいタグ)」は採らない。

## 理由と影響

- ビルダーのリポジトリに手を入れずに済む。ベースの版は `BUILDER_IMAGE` のまま 1 か所で決まる(派生はそれに追従する)
- 派生の増分は約 40MB、作成は手元で約 18 秒(2 回目以降はキャッシュ)。CI では毎回作る
- `run-host` は開発機の X(Wayland のセッションでは XWayland)のソケットと `XAUTHORITY` をコンテナに渡す。GPU は渡さないので描画はソフトウェア(`LIBGL_ALWAYS_SOFTWARE=1`)
