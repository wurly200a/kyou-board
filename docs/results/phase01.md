# Phase 01 結果: 開発基盤(3 ターゲットで "hello")

- 期間: 2026-11-28 〜 2026-11-28
- prompt: `docs/prompts/phase01.md`(Addendum の有無: あり)
- 子フェーズ: `docs/prompts/phase01a.md`、`docs/prompts/phase01b.md`(01a を閉じてから作成)。results と close-phase は子ごと

## Step 0 の結果

調査日: 2026-11-28。出し直しは `scripts/run.sh probe-builder` / `scripts/run.sh probe-qemu-hello`。
ログの控え: `captures/phase01/step0/`(git 管理外)。

### 調査結果(確認済み)

| 項目 | 結果 |
|---|---|
| ビルダーイメージ | `ghcr.io/wurly200a/builder-esp32/esp-idf-v5.5`(タグ指定なし = `latest`、digest `sha256:01abb0f2…`、2026-08-09 作成)。Ubuntu 24.04 |
| ESP-IDF | v5.5.5(`IDF_PATH=/opt/esp-idf`、`IDF_TOOLS_PATH=/opt/espressif`) |
| esptool | v4 系(サブコマンドは `merge_bin` のように下線区切り。`merge-bin` は通らない) |
| ホスト向けツール(イメージ内) | cmake 3.28.3、ninja 1.11.1、gcc/g++ 13.3.0、make、git、python3 3.12、pkg-config がある |
| GoogleTest | **イメージにない**。apt の `libgtest-dev` 1.14.0 が入手可能 |
| SDL2 | イメージにない(phase03 で必要になる) |
| QEMU | **イメージにない**。`idf_tools.py install qemu-xtensa`(esp_develop_9.2.2_20260417)は、実行時ライブラリ `libSDL2-2.0.so.0` と `libslirp.so.0` が無いため動作確認で失敗し、自動で削除される。apt で `libsdl2-2.0-0 libslirp0` を入れると導入でき、QEMU 9.2.2 が起動する |
| QEMU で hello_world | 使い捨てコンテナ(上記ライブラリを導入)で IDF の hello_world をビルド(約 20 秒)→ `merge_bin` で 4MB のフラッシュイメージ → `qemu-system-xtensa -machine esp32 -nographic` で起動し、約 2 秒で `Hello world!` を検出できた |
| エントリポイント | `/usr/local/bin/entrypoint.sh`。root で起動されると、作業ディレクトリの所有者に uid/gid を合わせ、`/dev/ttyUSB0` などのグループに参加させてから `gosu` で降格する。**`in_builder` は `-u` で起動するため、この処理を通らない**(手元は uid 1000 = イメージの ubuntu と一致しているので現状は問題なし) |
| 権限 | `-u 1000` で `/opt/espressif` に書き込める。sudo は無い(実行時に apt は使えない) |
| 実機の接続 | ホストに `/dev/ttyUSB0`(root:dialout, gid 20)。ホストのユーザーは dialout に所属。`--device /dev/ttyUSB0 --group-add 20` でコンテナから読み書き可能(ポートは開いていない) |
| ホストのツール | ホストには esptool / idf.py が無い |

### 決めること(選択肢と推奨)

1. **ディレクトリ構成** — 推奨:
   ```
   core/        ハードウェア非依存の C++(hello のロジック)。普通の CMake ライブラリ兼 ESP-IDF コンポーネント
                (CMakeLists.txt で ESP_PLATFORM を見て idf_component_register / add_library を切り替え)
   firmware/    ESP-IDF プロジェクト(main/、sdkconfig.defaults)。core をコンポーネントとして取り込む
   host/        ホスト用 CMake プロジェクト(実行ファイル + tests/ の GoogleTest)。core をリンク
   build/firmware, build/host   出力先(git 管理外)
   ```
   代替: ルートを IDF プロジェクトにしてホストを `test/host/` に置く(IDF の慣例に近いが、ホストのアプリ実行と分けにくい)。
2. **QEMU と GoogleTest の補い方**(→ ADR-0010)
   - A. **ビルダーイメージ(`builder-esp32`、別リポジトリ)を拡張**して `libsdl2-2.0-0 libslirp0 libgtest-dev` と `qemu-xtensa` を入れ、新しいタグを切る。手元・CI が同じイメージのまま。**推奨**(イメージの所有者は同じ人。外部リポジトリの変更なので要承認)
   - B. このリポジトリに派生イメージ(`docker/builder/Dockerfile`、`FROM` 元イメージ)を置き、タスクで `docker build` する。リポジトリ内で完結 / CI で毎回ビルドかキャッシュが要る
   - C. タスク実行時に導入する。root が必要で `in_builder`(`-u`)では apt できず、毎回の時間もかかる。非推奨
   - いずれの場合も `BUILDER_IMAGE` は**タグ(または digest)で固定**することを推奨(現在は暗黙の `latest`)
3. **書き込み・シリアルモニタの実行場所** — 推奨: **コンテナ内**(`--device` + `--group-add` で動作を確認済み。ホストには esptool が無い。[REQ-109](../requirements/REQ-109.md) とも合う)。
   ポートは `ESP_PORT`(既定 `/dev/ttyUSB0`、`.env.local` で変更)。
   モニタは `idf.py monitor` が TTY 前提のため、常駐タスクでは pyserial(IDF の Python 環境にある)で読んで標準出力に流す小さなスクリプトを使う(→ ADR-0011)
4. **ホストのビルド・テストもコンテナで行う** — 推奨: はい(cmake・g++ がイメージにあり、GoogleTest は 2 で補う)
5. **GoogleTest の入手方法** — 推奨: 2 のイメージに `libgtest-dev` を入れ、`find_package(GTest)` で使う。
   代替: CMake の FetchContent(ビルド時にネットワークが要る)、vendoring(リポジトリが重くなる)
6. **QEMU スモークテストの判定** — 推奨: `merge_bin` で 4MB イメージ → `qemu-system-xtensa -nographic` をタイムアウト付きで起動 →
   期待文字列(例: `kyou-board hello target=qemu`)をログから検出したら終了コード 0、タイムアウトなら 1。今回の試行と同じ方式
7. **[REQ-101](../requirements/REQ-101.md) の SDL ウィンドウ** — 人の承認済み(2026-11-28): phase01 ではログ出力のみとし、SDL は phase03 に回す。
   [REQ-101](../requirements/REQ-101.md) は本フェーズでは一部達成として扱う

### 追加調査: ビルダーイメージを拡張したときのサイズ(2026-11-28、決定 2 = A の確認)

出し直し: `scripts/run.sh probe-image-size`(公開中のイメージに追加分を重ねた派生イメージを作って測り、最後に消す)。

| 追加するもの | 展開後 | gzip 圧縮(pull 時の目安) |
|---|---|---|
| qemu-xtensa(esp_develop_9.2.2_20260417、dist の tar.xz は削除) | 74.3MB | 約 23MB |
| libsdl2-2.0-0 + libslirp0(依存のうちベースに無いもの) | 11.8MB | 未計測(展開後の値から 5MB 前後と**推定**) |
| libgtest-dev | 7.7MB | 約 1.1MB |
| 合計 | **約 94MB** | **約 30MB(推定)** |

- 元のイメージは展開後で約 16GB(NuttX 用のツール群なども含む)。増分は 0.6% 程度
- 導入後、`export.sh` を読むと `qemu-system-xtensa` が PATH に載る(確認済み)
- builder-esp32 は「公開済みのパッチ版は作り直さない」運用(`esp-idf-versions.json` の `_comment`)。
  既存の `esp-idf-v5.5:5.5.5` に足すには force rebuild が要るため、**派生ステージ `esp-idf-v5.5-qemu` を追加し、
  `esp-idf-versions.json` に `"esp-idf-v5.5-qemu": ["5.5.5"]` を足す**案を作った(既存の CI のマトリクスにそのまま乗る)。
  案は Dockerfile・esp-idf-versions.json・README.md の 3 ファイル(このリポジトリには含めない。人が builder-esp32 に反映する)
- ステージ全体(IDF の clone から)のビルドは手元では試していない(ディスクの空きが 13GB で、イメージが約 16GB のため)。
  追加ステージの RUN は、公開中のイメージの上で同じコマンドを実行して確認した
- 反映後の `BUILDER_IMAGE` は `ghcr.io/wurly200a/builder-esp32/esp-idf-v5.5-qemu:5.5.5`(タグで固定)とする予定

### 追加調査: 公開されたイメージの確認(2026-11-28)

- 人が builder-esp32 に案を反映し、`ghcr.io/wurly200a/builder-esp32/esp-idf-v5.5-qemu:5.5.5` が公開された
  (digest `sha256:6c434d1a0af0092099f9a334c3ec7d0ae387e6a74752162905ead5af46ac1081`、圧縮後 8.27GiB、19 レイヤー)
- `BUILDER_IMAGE=<上記> scripts/run.sh builder-info`: ESP-IDF v5.5.5、`qemu-system-xtensa` 9.2.2 が PATH 上にある
- `in_builder` から `/usr/include/gtest` と `GTestConfig.cmake` が見える(`find_package(GTest)` が使える見込み)
- 既存の `esp-idf-v5.5` とはレイヤーを共有しないため、手元では約 16GB を追加で取得する(ディスクの空きに注意)

### ハーネスの気づき(harness ブランチで直す候補。phase ブランチでは直していない)

- `scripts/lib/builder.sh` の `in_builder` が `-u` と `HOME=/tmp` で起動しており、イメージのエントリポイント(uid 合わせ・デバイスのグループ参加)を使っていない。
  CI(GitHub のランナーは uid 1001)では passwd に無いユーザーになる。`-u` をやめて `HOST_UID`/`HOST_GID` を渡す形にするか要検討
- `scripts/tasks/builder-info.sh` は QEMU を `PATH` 上でしか探さないため、idf_tools で入っている場合も「not found」になる
- `builder.sh` の NOTE(タグ・中身は phase01 で確認)は、この結果で解消できる

### 分割案

承認後の Step が 7 つ(6 を超える)で、「ホスト + QEMU + CI」と「実機」は別々に使える(別々に PR にできる)成果物なので、**分割を推奨**する。

| 子 | 範囲 | 対象 REQ(`phase:` を書き換える) |
|---|---|---|
| 01a | ビルダー対応、ホスト・FW ビルド、QEMU スモークテスト、CI | [REQ-101](../requirements/REQ-101.md)(一部)、[REQ-102](../requirements/REQ-102.md)、[REQ-105](../requirements/REQ-105.md)、[REQ-106](../requirements/REQ-106.md)、[REQ-109](../requirements/REQ-109.md) |
| 01b | 実機への書き込み、シリアルモニタ、常駐タスクの起動・停止 | [REQ-103](../requirements/REQ-103.md)、[REQ-104](../requirements/REQ-104.md)(ホスト・QEMU のログは 01a でも満たすが、モニタが揃うのは 01b) |

### 作業計画

**01a**(ブランチ `phase/01a-host-qemu-ci`)
1. ビルダーイメージの対応: 決定 2 の方式で QEMU・GoogleTest を使えるようにし、`BUILDER_IMAGE` をタグで固定。ADR-0010
   — 完了確認: `scripts/run.sh builder-info` で QEMU と GoogleTest が見える
2. ディレクトリ構成(`core/` `firmware/` `host/`)と共通の hello、ホストのビルド・実行・単体テスト(タスク `build-host` / `run-host` / `test`、テスト `Req101_HelloMessage`)
   — 完了確認: `scripts/run.sh test` が通り、`run-host` のログに hello が出る
3. ファームウェアのビルド(タスク `build`、`in_builder` 経由)
   — 完了確認: `scripts/run.sh build` が通り、`build/firmware/` にイメージが出る
4. QEMU の常駐タスク(`sim.daemon`)とスモークテスト(`sim-test`)
   — 完了確認: `scripts/run.sh sim-test` が通る。`run.sh sim` / `run.sh stop sim` で起動・停止でき、`logs/sim.log` に残る
5. CI への組み込み(`ci.sh` に build / test / sim-test、`.vscode/tasks.json`)、設計書 03・08 の更新
   — 完了確認: 手元の `scripts/run.sh ci` と GitHub Actions が通り、logs が artifact に残る

**01b**(01a を閉じてから prompt を作る。ブランチ `phase/01b-device`)
1. 書き込みタスク(`flash`)とシリアルモニタの常駐タスク(`monitor.daemon`)、ADR-0011
2. 実機での確認(承認): 書き込み → `logs/monitor.log` に hello → `stop monitor`。証拠は `captures/phase01b/`
3. 設計書・REQ の整合

### 人に決めてほしいこと

- 分割する(01a / 01b)か
- 決定 1〜6 を推奨どおりにするか。特に決定 2(A: `builder-esp32` イメージを拡張する / B: このリポジトリに派生イメージを置く)
- 決定 2 で A を選ぶ場合、`builder-esp32` の更新は誰がするか(このセッションからはそのリポジトリを触らない)

## 要約

3 ターゲット(ホスト・QEMU・実機)で同じ共通コアの hello をログに出せるようになった。ビルド・テスト・QEMU・書き込み・モニタはすべて
ビルダーコンテナ内の run.sh タスクで、手元と CI が同じ `scripts/run.sh ci` を通る。作業は 01a(ホスト・QEMU・CI)と 01b(実機)に分けた。

## REQ 達成状況

子フェーズの results に根拠を書いた。ここでは一覧だけ。

| REQ | 結果状態 | 根拠 |
|---|---|---|
| [REQ-101](../requirements/REQ-101.md) | 一部達成・持ち越し(planned、phase 03) | `docs/results/phase01a.md`(SDL ウィンドウ以外は達成) |
| [REQ-102](../requirements/REQ-102.md) | verified | `docs/results/phase01a.md` |
| [REQ-103](../requirements/REQ-103.md) | verified | `docs/results/phase01b.md` |
| [REQ-104](../requirements/REQ-104.md) | verified | `docs/results/phase01b.md` |
| [REQ-105](../requirements/REQ-105.md) | verified | `docs/results/phase01a.md` |
| [REQ-106](../requirements/REQ-106.md) | verified | `docs/results/phase01a.md` |
| [REQ-109](../requirements/REQ-109.md) | verified | `docs/results/phase01a.md` |

### 実機確認の手順と結果(完了条件)

1. ボードを USB で接続(`/dev/serial/by-id/` に CP2102N が 1 つ出る。複数なら `ESPPORT` を設定)
2. `scripts/run.sh backup-flash`(任意。上書き前の控え)
3. `scripts/run.sh build` → `scripts/run.sh flash`
4. `scripts/run.sh monitor` → `logs/monitor.log` に `kyou-board hello target=esp32 version=<VERSION>`
5. `scripts/run.sh stop monitor`

2026-11-28 に上の手順で確認(`docs/results/phase01b.md`)。

## 判断と理由

- Step 0 の決定 1〜7(この prompt の Addendum)。分割は 01a / 01b
- [ADR-0010](../adr/0010-builder-image-qemu.md)(QEMU・GoogleTest 入りの派生イメージ)、[ADR-0011](../adr/0011-flash-monitor.md)(書き込み・モニタはコンテナ内)
- 子ごとの判断は各 results

## 設計書・文書の更新

- 子フェーズの results を参照(03・04・08・09、ADR-0010・0011)
- 未反映: `docs/workflow.md` §5 の既定イメージの記述(status.md の未反映リスト)

## 新規提案 REQ

- なし

## 証拠

- `captures/phase01/step0/`: builder-info・probe-builder・probe-qemu-hello・probe-image-size のログ(git 管理外)
- 出し直しに使うスクリプト: `scripts/tasks/probe-builder.sh`、`scripts/tasks/probe-qemu-hello.sh`、`scripts/tasks/probe-image-size.sh`

## 問題・学び

- ハーネスに反映したこと: `harness:` コミット(workflow の図を mermaid に、roadmap に prompt・results のリンク、herdr バックエンドと hpane.sh、`RUN_BACKEND=auto`)

- 最初の Step 0 で、ビルダーイメージに QEMU が無いことが分かった。親で調査して決め、子に分けたことで、01a・01b の Step 0 は残りの確認だけで済んだ
- phase ブランチに main をマージしてしまい、rebase に直した(workflow.md §7)
- 推定で手順を足した(CI のディスク掃除)が、測ったら不要だった
- phase ブランチから main へのマージの時期は未決(人が別途決める)

## 次フェーズへの申し送り

- phase02: 設計書の PDF 化と Release、要件の突き合わせ
- [REQ-101](../requirements/REQ-101.md) の SDL ウィンドウは phase03
- phase ブランチ(01、01a、01b)は main にまだ入っていない。マージの運用は人が決める
