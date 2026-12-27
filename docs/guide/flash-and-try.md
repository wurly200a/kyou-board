# 書き込んで、試す

[ガイドの最初に戻る](README.md) / 前: [組み立てる](assemble.md) / 次: [筐体に収める](enclosure.md)

コマンドは、Ubuntu の「端末」で 1 行ずつ実行します。

## 1. ソースを取ってくる

```bash
git clone https://github.com/wurly200a/kyou-board.git
cd kyou-board
```

このあとのコマンドは、すべてこの `kyou-board` のフォルダーで実行します。

## 2. Wi-Fi を設定する

時刻をインターネット(NTP)で合わせるために、家の Wi-Fi につなぎます。ESP32 がつなげるのは **2.4 GHz** の Wi-Fi(WPA2 / WPA3 Personal)です。

`kyou-board` のフォルダーに `.env.local` というファイルを作り、次の 2 行を書きます。`'` と `'` の間を、自分の Wi-Fi の名前(SSID)とパスワードにします。

```bash
KYOU_WIFI_SSID='Wi-Fi の名前'
KYOU_WIFI_PASSWORD='パスワード'
```

- `.env.local` は git に入らない設定になっています。**このファイルを人に渡したり、どこかに貼り付けたりしないでください。**
- 名前やパスワードに `'` が入っているときは、`'` を `'\''` と書きます。
- 書かなくても動きます。そのときは Wi-Fi につながず、時刻も合いません。

書いたら、パスワードなどがリポジトリに入っていないことを確かめます。最後に `secret-scan: 0 error(s)` と出れば大丈夫です。

```bash
scripts/run.sh secret-scan
```

Wi-Fi の名前やパスワードを変えたときは、もう一度ビルドして書き込みます(次の 3・4)。

## 3. ビルドする

```bash
scripts/run.sh build
```

最初の 1 回は、ビルド用のイメージを取ってくるので時間がかかります。最後に `Project build complete.` と出れば成功です。
途中に `wifi credentials: from .env.local` と出れば、Wi-Fi の設定が入っています(`none` なら入っていません)。

ビルドしたファイル(`build/` のフォルダー)には Wi-Fi のパスワードが入るので、人に渡さないでください。

## 4. 書き込む

ESP32 とパソコンを USB ケーブルでつなぎます。ボードの赤い LED がつきます。

```bash
scripts/run.sh flash
```

**ボードに今入っているプログラムは、上書きされて消えます。** 最後に `flash: done` と出れば成功です。

## 5. 試す

書き込みが終わると、自動で動き始めます。最初は「時刻を合わせています」と出て、Wi-Fi で時刻が合うと、今日と明日のゴミの品目が出れば成功です(下は 12 月 16 日の例)。

<img src="../images/screens/today-tomorrow.png" width="384" alt="画面の例: 12/16(水) 15:00、今日 なし、明日 資源 枝木、次の可燃 12/18(金)">

| 行 | 中身 |
|---|---|
| 1 行目 | 日付・曜日・時刻 |
| 今日・明日 | その日の品目(アイコンと名前)。ない日は「なし」 |
| 4 行目 | 今日・明日に出ていない品目のうち、次の収集がいちばん近いもの |

Wi-Fi を設定していないと、「時刻を合わせています」のままです(「2. Wi-Fi を設定する」)。次からは、USB をつなぐだけで同じように動きます。

前の晩(20:00〜24:00)と当日の朝(6:00〜9:00)の知らせ、「済み」のボタンの使い方は、[マニュアル](../manual/README.md)を見てください。

## ログを見る

画面が出ないときなど、ボードが何をしているかを見られます。

```bash
scripts/run.sh monitor          # 見始める(ボードは再起動する)
tail -f logs/monitor.log        # 表示する。終わるときは Ctrl+C
scripts/run.sh stop monitor     # 見るのをやめる
```

うまく動いていると、次の行が出ます。

```
kyou-board hello target=esp32 version=0.1.0
kyou-board input: ready (uart, minus gpio19, plus gpio21, enter gpio0; led gpio32)
kyou-board net: wifi connecting
kyou-board i2c scan: 0x3c
kyou-board display: oled ssd1306 i2c 0x3c (scl=22 sda=23)
kyou-board net: wifi connected
kyou-board net: got ip 192.168.x.x
kyou-board time: synced 2026-12-13 21:57:33 JST
```

### 時刻を確かめる

Wi-Fi につながると、数秒で `kyou-board time: synced` の行が出ます。日時が今の日本の時刻と合っていれば成功です(`got ip` のあとの数字は、家の Wi-Fi で変わります)。
Wi-Fi の名前とパスワードは、ログに出ません。

| ログ | 意味と、すること |
|---|---|
| `kyou-board net: no wifi credentials` | `.env.local` に Wi-Fi の設定がない。「2. Wi-Fi を設定する」をしてから、ビルドと書き込みをやり直す |
| `kyou-board net: wifi disconnected (reason 数字), retrying` が続く | Wi-Fi につながらない。名前とパスワード、2.4 GHz の Wi-Fi か、ルーターとの距離を確かめる |
| `kyou-board time: not synced`(起動から 30 秒) | 時刻がまだ合っていない。Wi-Fi につながっていれば、そのあとで `synced` が出ることがある |

電源を切ると時刻は消えます。電源を入れるたびに、Wi-Fi につないで合わせ直します。

「済み」は、電源を切っても、書き込み直しても残ります。起動のときに、次のどれかがログに出ます。

| ログ | 意味 |
|---|---|
| `kyou-board storage: nothing saved` | まだ一度も「済み」にしていない |
| `kyou-board storage: restored done 2026-12-17` | その日の「済み」を読み戻した |
| `kyou-board storage: restored done none` | 取り消したあと。「済み」はない |

### ボタンを押してみる

ログを見ている間に、ブレッドボードのタクトスイッチを押して離します。いつ押しても、1 回ごとに押した行と離した行が出ます。
左のスイッチ(SW2)は −(minus)、右のスイッチ(SW1)は +(plus)、ボードの「BOOT」と書かれたボタンは Enter です。
「済み」と取り消しは Enter で行います。− と + は、今はログに出るだけです。

```
kyou-board input: minus press (gpio)
kyou-board input: minus release (gpio)
kyou-board input: plus press (gpio)
kyou-board input: plus release (gpio)
kyou-board input: enter press (gpio)
kyou-board reminder: enter ignored (outside the hours)
kyou-board input: enter release (gpio)
```

`reminder:` の行は、押した時刻と、その日がゴミの日かで変わります。

| ログ | 意味 |
|---|---|
| `done 2026-12-17`、`undo 2026-12-17` | その日の分を「済み」にした、取り消した。画面も変わる |
| `kyou-board enter: ignored (too soon)` | 知らせか「済み」が変わってから約 1 秒の間なので、何もしない |
| `... ignored (outside the hours)` | 9:00〜20:00 なので、何もしない |
| `... ignored (no collection on ...)` | ゴミの日ではないので、何もしない |
| `... ignored (time not synced)` | 時刻がまだ合っていない |

LED は、知らせの時間に点滅します。点滅を始めると `kyou-board led: blink`、止まると `kyou-board led: off` が出ます。

BOOT ボタンを**押したまま**電源を入れたりリセットしたりすると、書き込みを待つ状態になって画面が出ません。そのときは、ボタンを離して USB を抜き差ししてください。

うまくいかないときは、[困ったとき](README.md#困ったとき)を見てください。

## 新しい版にする

```bash
git pull
scripts/run.sh build
scripts/run.sh flash
```
