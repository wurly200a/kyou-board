---
id: ADR-0026
title: ルールの品目に表示名とアイコンを持たせ、ルールのデータをビルド時に埋め込む
status: accepted
date: 2026-12-13
reqs: [REQ-001, REQ-004]
supersedes:
---

## 背景

画面には品目を「アイコン + 漢字 2 文字」で出す([REQ-001](../requirements/REQ-001.md)、phase08 の Addendum)。品目の名前(例: 剪定枝木)の先頭 2 文字が表示に向くとは限らない(剪定ではなく枝木と出したい)。
また、収集ルールのデータ(`src/rules/default.rules`)は、今はホストの単体テストがファイルを読むだけで、ファームウェアに入っていない(U-24)。ADR-0022 の書式を広げる。

## 選択肢

表示名とアイコン:

1. `item` の行の後ろに `short=<表示名>` と `icon=<名前>` を書けるようにする(省けば先頭 2 文字、アイコンなし) — データだけで地域ごとに決められる / 書式が少し長くなる
2. 表示名とアイコンをコードの表で持つ — 書式は変わらない / 品目を変えるたびにコードを変える

埋め込み:

1. ファームウェアは ESP-IDF の `EMBED_TXTFILES`、ホストは CMake が生ソースの文字列(`R"kyou(...)kyou"`)の C++ を生成する。core からは同じ関数 `kyou::default_rules_text()` で読む
2. ファイルシステム(LittleFS など)に置いて実行時に読む — 書き換えやすい / 保存の仕組み(phase09)が要る

## 決定

どちらも 1(wurly200a の同意、会話、2026-12-13。phase08 Step 0 の決めること 7、phase08a Step 0 の決めること 5)。

- 書式: `item <記号> <名前> [short=<表示名>] [icon=<アイコン>]`。アイコンは `fire`・`bottle`・`bulb`・`branch`(`kyou::collection::kIconNames`)。知らないアイコン・知らない key・空の値は、行番号付きの誤り。
- 埋め込み: `kyou/rules_data.hpp` の `kyou::default_rules_text()`。ホストは `src/host/CMakeLists.txt` が `rules_data.cpp` を生成し(ルールのファイルが変わると CMake をやり直す)、ファームウェアは `src/firmware/main/rules_data.cpp`(`_binary_default_rules_start`)。

## 理由と影響

- ルールを変えたら、ビルドし直して書き込む(保存と書き換えは phase09・M2)。
- 表示名の字は、フォントの字の一覧に入る(`scripts/lib/font_chars.py` が `short=` を集める。ADR-0025)。表示名を変えたら `scripts/run.sh font` を実行する。
- 単体テスト `Req001_RulesEmbedded.SameAsTheFileAndValid` が、埋め込んだ中身とファイルが同じで、誤りなく読めることを確かめる。
