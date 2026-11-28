# Phase 01a: ホスト・QEMU・CI で "hello"

- 作成日: 2026-11-28
- 対象 REQ: [REQ-101](../requirements/REQ-101.md)(SDL ウィンドウ以外), [REQ-102](../requirements/REQ-102.md), [REQ-105](../requirements/REQ-105.md), [REQ-106](../requirements/REQ-106.md), [REQ-109](../requirements/REQ-109.md)
- 設計書更新範囲: `docs/architecture/03-software.md`(ディレクトリ構成)、`docs/architecture/08-build-test-ci.md`(タスク一覧・コンテナ・テスト種別)。ADR-0010(ビルダーイメージの QEMU・GoogleTest)を追加
- 親フェーズ: `docs/prompts/phase01.md`(Step 0 の結果: `docs/results/phase01.md`)

## 目的

同じソースから、ホストと QEMU で "hello" をログに出し、ホスト単体テストと QEMU スモークテストを
`scripts/run.sh ci` と GitHub Actions で同じ中身で通す。

## 前提・既知の事実

親の Step 0 で確認・決定したこと(再調査しない):

- ビルダーイメージは `ghcr.io/wurly200a/builder-esp32/esp-idf-v5.5-qemu:5.5.5`(人が builder-esp32 に追加・公開済み)。
  ESP-IDF v5.5.5、`qemu-system-xtensa` 9.2.2 が `export.sh` で PATH に載る、`libgtest-dev`(GoogleTest 1.14、`GTestConfig.cmake` あり)、
  cmake 3.28 / ninja / g++ 13 がある。SDL2 の開発用パッケージは無い(phase03 で必要)
- ディレクトリ: `core/`(ハードウェア非依存の C++、CMake ライブラリ兼 ESP-IDF コンポーネント)、`firmware/`(ESP-IDF プロジェクト)、
  `host/`(ホスト用 CMake: 実行ファイル + `tests/` の GoogleTest)。出力は `build/firmware`、`build/host`
- ホストのビルド・テストもビルダーコンテナ内で行う(`in_builder`)
- esptool は v4 系(`merge_bin` のように下線区切り)
- QEMU スモークテスト: `merge_bin --fill-flash-size 4MB` でフラッシュイメージを作り、`qemu-system-xtensa -nographic -machine esp32
  -drive file=<img>,if=mtd,format=raw` をタイムアウト付きで起動、期待文字列を検出したら成功。IDF の hello_world では約 2 秒で出た
- `in_builder` は `-u $(id -u):$(id -g)` と `HOME=/tmp` で起動するため、イメージの entrypoint(uid 合わせ)を通らない。
  手元(uid 1000)では問題なし。CI のランナーは uid 1001 の見込み(**要確認**)
- [REQ-101](../requirements/REQ-101.md) の SDL ウィンドウは phase03 に持ち越し
- ハーネス(作法・手順書・テンプレート・run.sh・check・CI の枠組み)の変更は phase ブランチでは行わない(`docs/workflow.md` §7)

## Step 0: 調査・計画(残りの確認だけ。ここまでやって止まる)

- CI と同じ uid(1001 など、1000 以外)で `in_builder` を使ったとき、IDF のビルドと QEMU が動くか(`-u 1001:1001` で試す)
- `BUILDER_IMAGE` の既定値の変更先の確認: `scripts/lib/builder.sh` と `.github/workflows/ci.yml` はハーネス側のファイル。
  イメージの選択は本フェーズの決定(ADR-0010)なので phase ブランチで変える案と、harness ブランチで変える案を示し、人に決めてもらう
- 結果は `docs/results/phase01a.md` の「Step 0 の結果」に書き、Step 1 以降の計画を確定して承認を待つ

## Step 1: ビルダーイメージの切り替え

- やること: `BUILDER_IMAGE` を `esp-idf-v5.5-qemu:5.5.5` に変更(Step 0 で決めた場所)。ADR-0010 を書く。`builder.sh` の NOTE の解消
- 完了確認: `scripts/run.sh builder-info` で ESP-IDF v5.5.5 と QEMU 9.2.2 が表示される

## Step 2: ディレクトリ構成とホストの hello・単体テスト

- やること: `core/`(hello のメッセージを作る関数。ターゲット名を引数に取る)、`host/`(実行ファイルと GoogleTest)を作る。
  タスク `build-host`、`run-host`、`test` を追加。テスト名は `Req101_HelloMessage` のように REQ ID を含める
- 完了確認: `scripts/run.sh test` が通る。`scripts/run.sh run-host` のログに `kyou-board hello target=host` が出る

## Step 3: ファームウェアのビルド

- やること: `firmware/`(ESP-IDF プロジェクト、`core` をコンポーネントとして使う、`sdkconfig.defaults`)を作り、タスク `build` を追加
- 完了確認: `scripts/run.sh build` が通り、`build/firmware/` にイメージが出る

## Step 4: QEMU の常駐タスクとスモークテスト

- やること: タスク `sim.daemon`(QEMU を起動したままにする)と `sim-test`(起動 → `kyou-board hello target=qemu` を検出 → 終了コードで判定)を追加。
  ファームウェアが QEMU 上で動いていることをターゲット名で区別する方法(例: Kconfig / ビルド時の定義、または QEMU 検出)は実装時に決めて results に書く
- 完了確認: `scripts/run.sh sim-test` が通る。`scripts/run.sh sim` で起動、`scripts/run.sh stop sim` で停止でき、`logs/sim.log` にログが残る

## Step 5: CI への組み込みと設計書

- やること: `scripts/tasks/ci.sh` の steps に `build-host` / `test` / `build` / `sim-test` を追加し、`.vscode/tasks.json` にタスクを足す。
  `docs/architecture/03-software.md`、`08-build-test-ci.md` を更新
- 完了確認: 手元で `scripts/run.sh ci` が通る。push 後に GitHub Actions が通り、logs が artifact に残る

## 完了条件

- 対象 REQ の受け入れ基準:
  - [REQ-101](../requirements/REQ-101.md): Linux 上でビルド・実行できる(ログ出力。SDL は phase03)、ホスト単体テストが実行できる、手順が run.sh のタスク
  - [REQ-102](../requirements/REQ-102.md): ESP32 向けにビルドしたファームウェアが QEMU で起動してログを出す。CI でも QEMU 実行と自動判定ができる
  - [REQ-105](../requirements/REQ-105.md): CI はビルダーコンテナでファームウェアをビルドし、ホスト単体テストと QEMU スモークテストが走り、ログが artifact に残る
  - [REQ-106](../requirements/REQ-106.md): CI は `scripts/run.sh ci` を呼ぶだけで、手元で通れば CI も通る
  - [REQ-109](../requirements/REQ-109.md): ファームウェアのビルドは `in_builder` 経由、イメージは `BUILDER_IMAGE` で一元管理
- `scripts/run.sh ci` が手元で通り、GitHub Actions も通る
- `docs/results/phase01a.md` に REQ ごとの根拠を書く

## 範囲外

- 実機への書き込み・シリアルモニタ([REQ-103](../requirements/REQ-103.md)、[REQ-104](../requirements/REQ-104.md) は phase01b)
- SDL ウィンドウ・LVGL・OLED(phase03)
- ハーネスの改善(気づいたら results に書き、harness ブランチで直す)

<!-- 承認(確定)後は本文を書き換えない。範囲の変更・Step 0 の承認内容は Addendum として末尾に追記する -->

## Addendum 2026-11-28: Step 0 の承認

- Step 0 の結果: `docs/results/phase01a.md`「Step 0 の結果」
- uid が 1000 以外でも今の `in_builder` で IDF のビルドと QEMU が動くことを確認。`in_builder` は変更しない
- `BUILDER_IMAGE` の既定値(`scripts/lib/builder.sh`、`.github/workflows/ci.yml`)は **phase ブランチで変える**(案 A)。harness の既定値は元のまま
- Step 1〜5 は本文のまま。分割しない
