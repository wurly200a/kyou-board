---
id: ADR-0030
title: 筐体の CAD は build123d を、ghcr に置いた専用のイメージで動かす
status: accepted
date: 2026-12-19
reqs: [REQ-115]
supersedes:
---

## 背景

M2 で、ブレッドボードの試作機を 3D プリントの筐体に収める([REQ-115](../requirements/REQ-115.md))。
筐体の形はコードと設定のテキストから作り、手元と CI で同じものができるようにしたい。
CAD の道具と、それを動かす場所を決める必要があった(phase10 Step 0)。

## 選択肢

道具:

1. build123d(Python。Open CASCADE のカーネル)— コードで形を書け、STEP・STL・SVG を書き出せる / 依存が大きい(約 680 MB)
2. OpenSCAD — 軽い / STEP を書き出せず、メッシュ(CSG)だけになる
3. GUI の CAD(FreeCAD など)で作ったファイルを正にする — 形を手で直しやすい / 差分が読めず、作り直せることを CI で確かめにくい

動かす場所:

1. タスクのたびに `docker build` する(設計書の PDF の `docker/doc/` と同じ)— 仕組みが小さい / キャッシュのない CI では毎回約 1 分かかる
2. 手動のワークフローでイメージを作って ghcr に push し、手元と CI はそれを pull する — 速く、手元と CI で同じバイト列のイメージを使える / イメージを更新するときに、ワークフローの実行が要る
3. 手元の uv で入れる — 速い / 手元と CI で環境がずれやすく、使う人に uv を入れてもらう必要がある

## 決定

- 道具は **build123d**(0.15.0)。正の出力は STEP、印刷用に STL、見た目は線画の SVG。STEP・STL はコミットしない
- 動かす場所は **2**: `docker/enclosure/Dockerfile`(ダイジェストで固定した `python:3.12-slim`、`libgl1`、ハッシュで固定した依存の一覧 `requirements.txt`)から、
  `.github/workflows/enclosure-image.yml` を手動で実行して `ghcr.io/wurly200a/kyou-board/enclosure:<TAG>` を作る。タグの正は `docker/enclosure/TAG`。
  同じタグは上書きしない。タスクは `scripts/lib/enclosure.sh` の `in_enclosure` でそのイメージを使う(wurly200a の判断、#183 のコメント、2026-12-19)
- コードと寸法はリポジトリ直下の `enclosure/`。寸法は `enclosure/parts.toml` に、値ごとに出どころ(`datasheet:` / `measured:` / `estimate:` / `design:`)を付けて書き、ないと `enclosure-check` が失敗する。
  部品の位置は `docs/hw/breadboard.toml`(ADR-0019)の穴から計算する
- タスクは `scripts/run.sh enclosure`(STEP・STL を `build/enclosure/` へ、線画の SVG を `docs/images/enclosure/` へ)と `scripts/run.sh enclosure-check`(pytest。コミット済みの SVG が作り直したものと同じかも比べる)。CI は領域とジョブ `enclosure`、artifact `enclosure`
- 形を見るのは `scripts/run.sh enclosure-show`。同じイメージ(`ocp_vscode` 入り、`0.15.0-2` から)を `--network host` で動かし、ホストの OCP CAD Viewer(ポート 3939)に送る(wurly200a の依頼と同意、会話、2026-12-19。prompt の Addendum)。
  VS Code の拡張は、選ばれた Python に `ocp_vscode` がないとビューアを開かないため、`scripts/run.sh viewer-venv` で手元に `.venv` を作る。入れるのは `ocp_vscode` と、その backend が要る `nanocct` だけで、版はイメージに合わせる(`docker/enclosure/viewer-requirements.txt`。`enclosure-check` が一致を確かめる)。build123d は入れない(prompt の Addendum「ビューアのための手元の .venv」)

## 理由と影響

- これまでの道具はすべてコンテナで動かしている(ADR-0010、ADR-0012、ADR-0016)。イメージは 993 MB で、ビルダーや KiCad より小さい
- 測った値(phase10 Step 0・Step 1a、`docs/results/phase10.md`): キャッシュなしでイメージを作ると 47〜68 秒。形を作って書き出すのはコンテナの起動込みで約 3.5 秒。
  同じ入力から、STL と線画の SVG は毎回同じバイト列になり、STEP はヘッダーの作成時刻だけが違う
- build123d や依存を上げるときは、`requirements.in` を変えて `requirements.txt` を作り直し、`TAG` を上げてワークフローを実行し、そのタグで CI を通す。
  線画の SVG のバイト列が変わることがある(そのときは作り直してコミットする)
- ghcr のパッケージは公開(ログインなしで pull できることを 2026-12-19 に確かめた)。非公開にすると、手元と CI でログインが要る
- 書き方の一部(出どころ付きの寸法、線画の書き出し)は、wurly200a が手元に持つ build123d の筐体のコードから写した(MIT-0 で公開してよい。wurly200a の回答、会話、2026-12-19)
