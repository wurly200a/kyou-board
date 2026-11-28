# Phase 01a 結果: ホスト・QEMU・CI で "hello"

- 期間: 2026-11-28 〜 2026-11-28
- prompt: `docs/prompts/phase01a.md`(Addendum の有無: あり)
- 親: `docs/prompts/phase01.md`(Step 0 の結果: `docs/results/phase01.md`)

## Step 0 の結果

調査日: 2026-11-28。ログの控え: `captures/phase01a/step0/`(git 管理外)。

### 1. uid が 1000 以外での動作(確認済み)

出し直し: `BUILDER_IMAGE=ghcr.io/wurly200a/builder-esp32/esp-idf-v5.5-qemu:5.5.5 scripts/run.sh probe-uid [uid]`(既定 1001)

| 起動方法 | IDF のビルド(hello_world) | QEMU(`Hello world!` の検出) |
|---|---|---|
| A: `-u 1001:1001`, `HOME=/tmp`(今の `in_builder` と同じ。passwd に無いユーザー) | ok | PASS |
| B: `-u` なし、`HOST_UID=1001`(entrypoint が uid を合わせて gosu で降格) | ok | PASS |

- 今の `in_builder`(A)のままで、CI のランナー(uid 1001 の見込み)でも動く見込み。**`in_builder` の変更は不要**と判断する
  (親の Step 0 で挙げたハーネスの改善候補のうち、uid の件はここで解消)
- ただし、ビルドはコンテナ内の `/tmp` で試した。リポジトリのマウント先への書き込みは、CI ではチェックアウトの所有者 = ランナーの uid なので問題ない見込み(Step 5 の CI で確認する)

### 2. `BUILDER_IMAGE` の既定値をどこで変えるか(選択肢と推奨)

既定値は `scripts/lib/builder.sh`(`: "${BUILDER_IMAGE:=...}"`)と `.github/workflows/ci.yml`(`env:`)の 2 か所。どちらもハーネス側のファイル。

- A. **phase ブランチで変える**(推奨)。イメージの選択は本フェーズの決定(ADR-0010)で、プロジェクトの設定値。作法(手順・仕組み)は変わらない。
  harness はキックオフの状態を保つので、harness の既定値は元のイメージのまま残る(試運転をやり直すときは phase01 の Step 0 と同じ状態から始まる)
- B. harness ブランチで変える。harness → main → phase で取り込む。harness の試運転のやり直しでも新しいイメージが最初から使われるため、
  phase01 の Step 0(QEMU が無いことの発見)が再現しなくなる
- 推奨は A。あわせて、`builder.sh` の NOTE(「phase01 で確認すること」)の削除も phase ブランチで行う

### 作業計画(prompt の Step 1〜5 のまま。変更なし)

1. ビルダーイメージの切り替え(上の 2 で決めた場所)、ADR-0010
2. `core/` と `host/`、ホストの hello と GoogleTest(`build-host` / `run-host` / `test`)
3. `firmware/` のビルド(`build`)
4. QEMU の常駐タスク(`sim.daemon`)とスモークテスト(`sim-test`)
5. CI への組み込み、設計書 03・08 の更新

Step は 5 つで、成果物はひとつながり(ホスト・QEMU・CI)なので、これ以上は分割しない。

### 人に決めてほしいこと

- `BUILDER_IMAGE` の既定値の変更を phase ブランチで行うか(推奨 A)

## 要約

ESP-IDF v5.5.5 + QEMU 9.2.2 + GoogleTest のビルダーイメージに切り替えた。共通コア(`core/`)の hello を、ホスト(`run-host`)と
ESP32 のファームウェア(`build`)の両方から出せるようになった。QEMU のスモークテスト(`sim-test`)とホストの単体テスト(`test`)が、
手元の `scripts/run.sh ci` と GitHub Actions の両方で自動判定される。

## REQ 達成状況

| REQ | 結果状態 | 根拠(テスト名・確認手順・ログ) |
|---|---|---|
| [REQ-101](../requirements/REQ-101.md) | 一部達成・持ち越し(planned のまま、phase 03) | ホストのビルド・実行: `scripts/run.sh run-host` → `kyou-board hello target=host version=0.1.0`(`logs/run-host.log`)。単体テスト: `Req101_HelloMessage.ContainsTargetAndVersion`(`scripts/run.sh test`、`logs/test.log`)。手順は run.sh のタスク(`build-host` / `run-host` / `test`)。**SDL ウィンドウは未実装**(phase01 の Addendum で phase03 に持ち越し) |
| [REQ-102](../requirements/REQ-102.md) | verified | `scripts/run.sh sim-test`: `build/firmware/kyou-board.bin` を QEMU で起動し、`kyou-board hello target=esp32 version=0.1.0` を検出して PASS(`logs/sim-test.log`)。期待文字列を変えると FAIL になることも確認。CI でも同じタスクが走る(GitHub Actions run 46123826071 ほか)。単体テスト `Req102_HelloMessage.SameFormatForEsp32` |
| [REQ-105](../requirements/REQ-105.md) | verified | `.github/workflows/ci.yml` → `scripts/run.sh ci`(check → test → build → sim-test)。ビルドはビルダーコンテナ内。`logs/*.log` と `captures/` が artifact `logs` に残る(run 46123417128 / 46123826071 で確認) |
| [REQ-106](../requirements/REQ-106.md) | verified | CI のステップは `scripts/run.sh ci` だけ。手元で `build/` を消した状態からの `scripts/run.sh ci` が通過(`logs/ci.log`、close-phase 時に再実行)し、同じコミットで GitHub Actions も success |
| [REQ-109](../requirements/REQ-109.md) | verified | ファームウェアのビルド・QEMU・ホストビルドはすべて `in_builder`(`scripts/lib/builder.sh`)経由。イメージは `BUILDER_IMAGE`(既定は `scripts/lib/builder.sh`、CI は `ci.yml` の `env:`)。`scripts/run.sh builder-info` で IDF v5.5.5 / QEMU 9.2.2 を確認 |

## 判断と理由

- ビルダーイメージは QEMU・GoogleTest 入りの派生イメージ `esp-idf-v5.5-qemu:5.5.5` を別名で用意した(追加は約 94MB)。[ADR-0010](../adr/0010-builder-image-qemu.md)
- `BUILDER_IMAGE` の既定値は phase ブランチで変えた(harness はキックオフの状態を保つ。prompt の Addendum)
- `in_builder` は変えない(uid 1001 でも動くことを Step 0 で確認)
- QEMU と実機は同じファームウェアなので、ログの target はチップ名 `esp32`。QEMU かどうかはタスク(`sim` / `sim-test`)の側で区別する
- コアはホストでは CMake の静的ライブラリ、ESP-IDF ではコンポーネントとして同じソースを使う(`core/CMakeLists.txt` が `ESP_PLATFORM` で切り替え)
- バージョンはリポジトリ直下の `VERSION` を正とし、ホスト(`KYOU_VERSION`)と FW(`PROJECT_VER`)の両方に渡す

## 設計書・文書の更新

- 更新: `docs/architecture/03-software.md`(ディレクトリ構成、reqs に [REQ-102](../requirements/REQ-102.md))、`docs/architecture/08-build-test-ci.md`(タスク表・ビルダーコンテナ)、[ADR-0010](../adr/0010-builder-image-qemu.md)、`.vscode/tasks.json`
- 未反映(status.md の未反映リストへ): `docs/workflow.md` §5 の既定イメージの記述(ハーネスの文書。既存の項目のまま)

## 新規提案 REQ

- なし

## 証拠

- `captures/phase01a/step0/`: probe-uid のログ(git 管理外)
- コミットした証拠: なし(判断の根拠はすべてタスクの再実行で出し直せる。残す画像・写真はない)
- 出し直しに使うスクリプト: `scripts/tasks/probe-uid.sh`、`scripts/tasks/test.sh`、`scripts/tasks/sim-test.sh`、`scripts/tasks/ci.sh`

## 問題・学び

- ハーネスに反映したこと: `harness: default RUN_BACKEND to auto`(herdr の中では設定なしでペインを使う。フェーズ中に「ペインが全く使われていない」と分かったため)。
  ほかに phase01 の期間中の harness コミット(mermaid 図、roadmap のリンク、herdr バックエンド)

- IDF の `-D SDKCONFIG` に相対パスを渡すと `firmware/` 基準で解釈された。`$PWD` の絶対パスにした
- `sim` の停止で "sim: stopped" が 2 回出た。TERM のトラップ内で `trap - EXIT` を外して解消
- GitHub Actions のランナーのディスクを少ないと思い込み、容量を空ける手順を入れたが、実際は 87GB 空いていたので外した。推定で手順を足す前に測る

## 次フェーズへの申し送り

- phase01b: 実機への書き込み(`flash`)とシリアルモニタ(`monitor.daemon`)。ファームウェアは本フェーズの `build` の出力をそのまま使う。
  USB シリアルのデバイスをコンテナに渡す方法(`BUILDER_DOCKER_OPTS` の `--device`)と、ポートの指定方法を Step 0 で決める
- [REQ-101](../requirements/REQ-101.md) の SDL ウィンドウは phase03(LVGL)で扱う
- `builder-info` の QEMU 検出は実害なし(ハーネスの改善候補のまま)
