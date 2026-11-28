# Phase 01b 結果: 実機への書き込みとシリアルモニタ

- 期間: 2026-11-28 〜
- prompt: `docs/prompts/phase01b.md`(Addendum の有無: あり)
- 親: `docs/prompts/phase01.md`(Step 0 の結果: `docs/results/phase01.md`)。直前の子: `docs/results/phase01a.md`

## Step 0 の結果

調査日: 2026-11-28。出し直し: `scripts/run.sh probe-serial`(読み取りのみ)、`scripts/run.sh probe-serial-read [秒]`(リセットして読むだけ)。
ログの控え: `captures/phase01b/step0/`(git 管理外。MAC アドレスなど個体の識別子を含むので、results には書かない)。

### 1. USB シリアル(確認済み)

| 項目 | 結果 |
|---|---|
| デバイス | `/dev/ttyUSB0`。USB-UART は Silicon Labs CP2102N(ドライバ `cp210x`)。`/dev/serial/by-id/usb-Silicon_Labs_CP2102N_...-if00-port0` が付く |
| パーミッション | `root:dialout`、`crw-rw----`。手元のユーザーは `dialout`(gid 20)に所属 |
| チップ | ESP32-D0WD-V3(revision v3.1)、40MHz 水晶。ESP32-WROVER-E の内容と合う |
| フラッシュ | 8MB(manufacturer c8 = GigaDevice、device 4017) |

### 2. コンテナからのアクセス(確認済み)

- `--device /dev/ttyUSB0:/dev/ttyUSB0 --group-add 20`(デバイスの gid)を `BUILDER_DOCKER_OPTS` で渡すと、今の `in_builder`(`-u uid:gid`)のまま
  `esptool.py chip_id` / `flash_id` が通る(esptool v4.14.0)
- `--group-add` なしでは権限エラー(`Hint: Try to add user into dialout or uucp group.`)。gid はホストのデバイスから `stat -c %g` で取る
- TTY なしで pyserial(3.5)で読める: リセット(RTS=EN をパルス)して 5 秒読むと起動ログが取れた。`python -m serial.tools.miniterm` もイメージにある

### 3. 気づいたこと

- **ボードには今、別のファームウェア(Zephyr、SSD1306 の表示)が書き込まれている。** Step 2 の書き込みで上書きされる
- 既存ファームウェアのログは ANSI のカラーコードを含む。ESP-IDF の既定もカラーあり(推定: `CONFIG_LOG_COLORS`)
- 既存のブートローダーは 4MB のヘッダで、`Detected size(8192k) larger than the size in the binary image header(4096k)` の警告を出していた

### 4. 決めること(選択肢と推奨)

1. ポートの指定
   - A(推奨): 環境変数 `ESPPORT`(`.env.local` に書ける)。未設定なら `/dev/serial/by-id/` が**ちょうど 1 つ**のときにそれを使い、0 または 2 つ以上ならエラーで止める
   - B: 既定 `/dev/ttyUSB0` 固定(USB の抜き差しで番号が変わると別の機器に書く恐れ)
2. シリアルモニタの実装
   - A(推奨): 小さな pyserial のスクリプト(`scripts/lib/serial_monitor.py`)をコンテナ内で動かす。行単位で出力し、ANSI のカラーコードは落としてログを読みやすくする。起動時のリセットはオプション(既定はリセットする: 起動ログから取れる)
   - B: `idf.py monitor`(TTY が要る。ログ・常駐タスクと相性が悪い)
   - C: `miniterm`(標準入力を読むので、常駐タスクでは扱いにくい)
3. 書き込みとモニタのポートの取り合い
   - A(推奨): `flash` の開始時にモニタが動いていれば止める(`run.sh stop monitor`)。書き込み後に自動で再開はしない(人やエージェントが `run.sh monitor` を呼ぶ)
   - B: モニタが動いていればエラーで止める
4. 書き込みの方法
   - A(推奨): `esptool.py write_flash @flash_args`(`build/firmware/flash_args` を使う。再ビルドしない)。モニタは `sim.daemon` と同じく、コンテナ名 + trap で後始末
   - B: `idf.py -p <port> flash`(必要なら再ビルドも走る)
5. フラッシュ容量の設定
   - A(推奨): 4MB のまま(QEMU のイメージも 4MB。8MB は保存を設計する phase08 で見直す)。警告は出るが動作に影響しない
   - B: 8MB に変える(QEMU のフラッシュイメージも 8MB に)
6. 既存ファームウェアのバックアップ
   - A(推奨): Step 2 の書き込み前に `esptool.py read_flash 0 0x800000` で `captures/phase01b/backup/` に吸い出す(読み取りのみ、数分)。git 管理外
   - B: バックアップしない

### 作業計画(prompt の Step 1〜3 のまま)

1. `flash` / `monitor.daemon`(上の決定どおり)、ポート解決の共通関数、ADR-0011。必要なら `backup-flash` タスク
   — 完了確認: `scripts/run.sh check`、ポートがない場合に分かりやすく止まる
2. 実機での確認(承認): バックアップ → 書き込み → `logs/monitor.log` に hello → `stop monitor`
3. 設計書 08・04、`.vscode/tasks.json`、`scripts/run.sh ci`

Step は 3 つで、成果物はひとつながりなので分割しない。

### 人に決めてほしいこと

- 決定 1〜6(推奨はすべて A)
- 既存の Zephyr のファームウェアを上書きしてよいか(バックアップの有無とあわせて)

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

- `captures/phase01b/step0/`: probe-serial、probe-serial-read のログ(git 管理外)
- 出し直しに使うスクリプト: `scripts/tasks/probe-serial.sh`、`scripts/tasks/probe-serial-read.sh`

## 問題・学び

(close-phase で記入)

## 次フェーズへの申し送り

(close-phase で記入)
