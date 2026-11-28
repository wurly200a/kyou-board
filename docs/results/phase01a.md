# Phase 01a 結果: ホスト・QEMU・CI で "hello"

- 期間: 2026-11-28 〜
- prompt: `docs/prompts/phase01a.md`(Addendum の有無: なし ※ Step 0 の承認後に追記)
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

(close-phase で記入)

## REQ 達成状況

(close-phase で記入)

## 判断と理由

(close-phase で記入)

## 設計書・文書の更新

(close-phase で記入)

## 新規提案 REQ

(close-phase で記入)

## 証拠

- `captures/phase01a/step0/`: probe-uid のログ(git 管理外)
- 出し直しに使うスクリプト: `scripts/tasks/probe-uid.sh`

## 問題・学び

(close-phase で記入)

## 次フェーズへの申し送り

(close-phase で記入)
