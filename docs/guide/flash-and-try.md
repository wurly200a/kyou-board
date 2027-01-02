# 書き込んで、試す

[ガイドの最初に戻る](README.md) / 前: [組み立てる](assemble.md) / 次: [筐体に収める](enclosure.md)

コマンドは、Ubuntu の「端末」で 1 行ずつ実行します。

## 1. ソースを取ってくる

```bash
git clone https://github.com/wurly200a/kyou-board.git
cd kyou-board
```

このあとのコマンドは、すべてこの `kyou-board` のフォルダーで実行します。

## 2. 食事の予定をつなぐ(使う人だけ)

go-han(家族の食事の予定を入れる自作のシステム)がなければ、ここは飛ばして「3. ビルドする」に進んでください。食事の画面と知らせは出ません。つなぐと、食事の予定がふだんの画面になり、ゴミの日の画面は − か + で見られます。

`kyou-board` のフォルダーに `.env.local` というファイルを作り、次の 2 行を書きます。

```bash
GOHAN_URL='https://go-han のサーバ'
DEVICE_TOKEN='go-han に設定したトークン'
```

- `https://` で始まる、最後に何も付けない URL にします。`http://` だとビルドが止まります。
- 2 行とも書くか、2 行とも書かないかのどちらかです。
- `.env.local` は git に入らない設定になっています。**このファイルを人に渡したり、どこかに貼り付けたりしないでください。**
- 自分のサーバをつなぐときは、[データの形](../architecture/06-time-network.md)に合わせます。

書いたら、トークンなどがリポジトリに入っていないことを確かめます。最後に `secret-scan: 0 error(s)` と出れば大丈夫です。

```bash
scripts/run.sh secret-scan
```

## 3. ビルドする

```bash
scripts/run.sh build
```

最初の 1 回は、ビルド用のイメージを取ってくるので時間がかかります。最後に `Project build complete.` と出れば成功です。
go-han をつないだときは、途中に `go-han: from .env.local` と出ます。そのときは、ビルドしたファイル(`build/` のフォルダー)に go-han のトークンが入るので、人に渡さないでください。

Wi-Fi の名前とパスワードは、ビルドには使いません。書き込んだあとに、スマートフォンから本体に設定します。

## 4. 書き込む

ESP32 とパソコンを USB ケーブルでつなぎます。ボードの赤い LED がつきます。

```bash
scripts/run.sh flash
```

**ボードに今入っているプログラムは、上書きされて消えます。** 最後に `flash: done` と出れば成功です。

## 5. Wi-Fi を設定する

書き込みが終わると、自動で動き始めます。最初は、画面に QR コードが出ます。

<img src="../images/screens/setup-join.png" width="384" alt="左に QR コード、右に スマホで、本体の名前、パスワードが出ている(値は例)">

スマートフォンでこの QR コードを読み、開いたページで家の Wi-Fi を選びます。手順は、マニュアルの[Wi-Fi を設定する](../manual/README.md#wi-fi-を設定する)を見てください。
一度設定すれば、電源を切っても、新しい版を書き込んでも残ります。

## 6. ゴミの日を設定する

Wi-Fi につながると「時刻を合わせています」と出て、時刻が合うと「ゴミの日が未設定」に変わります。どの地域の表も入っていないので、自分の地域の表を入れます。

1. 本体の − か + を押して、QR コードの画面を出します。
2. 同じ Wi-Fi につないだスマートフォンのカメラで、QR コードを読みます。設定画面が開きます。パソコンでは、本体の Enter を押すと出る名前かアドレスをブラウザで開き、本体のパスワードを入れます。
3. 「ゴミの日と、知らせる時刻を設定する」を開き、自治体の表を見ながら入れます。

手順は、マニュアルの[ゴミの日を設定する](../manual/README.md#ゴミの日を設定する)を見てください。

## 7. 試す

今日と明日のゴミの品目が出れば成功です(下は 12 月 16 日の例。地域は架空)。

<img src="../images/screens/today-tomorrow.png" width="384" alt="画面の例: 12/16(水) 15:00、今日 なし、明日 資源 枝木、次の可燃 12/18(金)">

| 行 | 中身 |
|---|---|
| 1 行目 | 日付・曜日・時刻 |
| 今日・明日 | その日の品目(アイコンと名前)。ない日は「なし」 |
| 4 行目 | 今日・明日に出ていない品目のうち、次の収集がいちばん近いもの |

次からは、USB をつなぐだけで同じように動きます。

前の晩(20:00〜24:00)と当日の朝(6:00〜9:00)の知らせ、「済み」のボタンの使い方は、[マニュアル](../manual/README.md)を見てください。

本体の − か + を押していくと設定画面を開く QR コードが出ます。同じ Wi-Fi につないだスマートフォンで読むと、使うものと画面の順も変えられます。手順は、マニュアルの[ブラウザから設定を変える](../manual/README.md#ブラウザから設定を変える)を見てください。

## ログを見る

画面が出ないときなど、ボードが何をしているかを見られます。

```bash
scripts/run.sh monitor          # 見始める(ボードは再起動する)
tail -f logs/monitor.log        # 表示する。終わるときは Ctrl+C
scripts/run.sh stop monitor     # 見るのをやめる
```

Wi-Fi を設定してあり、うまく動いていると、次の行が出ます。

```
kyou-board hello target=esp32 version=0.1.0
kyou-board input: ready (uart, minus gpio19, plus gpio21, enter gpio0; led gpio32)
kyou-board i2c scan: 0x3c
kyou-board display: oled ssd1306 i2c 0x3c (scl=22 sda=23)
kyou-board wifi: state confirmed
kyou-board net: wifi connecting
kyou-board net: wifi connected
kyou-board net: got ip 192.168.x.x
kyou-board time: synced 2026-12-13 21:57:33 JST
```

### 時刻を確かめる

Wi-Fi につながると、数秒で `kyou-board time: synced` の行が出ます。日時が今の日本の時刻と合っていれば成功です(`got ip` のあとの数字は、家の Wi-Fi で変わります)。
家の Wi-Fi の名前とパスワード、本体のパスワードは、ログに出ません。

| ログ | 意味と、すること |
|---|---|
| `kyou-board wifi: state unset` | Wi-Fi をまだ設定していない。画面に QR コードが出ている(「5. Wi-Fi を設定する」) |
| `kyou-board wifi: state trying` | 設定した Wi-Fi につながるかを確かめている(1 分まで) |
| `kyou-board wifi: state failed` | 設定した Wi-Fi につながらなかった。もう一度設定する |
| `kyou-board net: wifi disconnected (reason 数字), retrying` が続く | Wi-Fi につながらない。ルーターの電源と距離を確かめる。ルーターやパスワードを変えたなら、[設定をやり直す](../manual/README.md#wi-fi-を設定し直す) |
| `kyou-board time: not synced`(起動から 30 秒) | 時刻がまだ合っていない。Wi-Fi につながっていれば、そのあとで `synced` が出ることがある |

電源を切ると時刻は消えます。電源を入れるたびに、Wi-Fi につないで合わせ直します。

「済み」は、電源を切っても、書き込み直しても残ります。起動のときに、次のどれかがログに出ます。

| ログ | 意味 |
|---|---|
| `kyou-board storage: nothing saved` | まだ一度も「済み」にしていない |
| `kyou-board storage: restored done 2026-12-17` | その日の「済み」を読み戻した |
| `kyou-board storage: restored done none` | 取り消したあと。「済み」はない |

### 食事の予定を確かめる

go-han をつないだときは、時刻が合ってから 10 秒ほどで `fetched` の行が出ます。接続先・トークン・名前・予定は、ログに出ません。

| ログ | 意味と、すること |
|---|---|
| `kyou-board gohan: off` | go-han を設定していない |
| `kyou-board gohan: fetched in 6956 ms (heap min 137016)` | 予定を取れた。5 分ごとに出る |
| `kyou-board gohan: failed (denied)` | トークンが違う。`DEVICE_TOKEN` を直して、ビルドと書き込みをやり直す |
| `kyou-board gohan: failed (no connection)` | サーバにつながらない。URL とサーバを確かめる。1 分ごとに試し直す |
| `kyou-board meals: 1 unconfirmed`、`confirmed 1` | 知らせる変更が 1 件ある、Enter で確認した |

### ボタンを押してみる

ログを見ている間に、ブレッドボードのタクトスイッチを押して離します。いつ押しても、1 回ごとに押した行と離した行が出ます。
左のスイッチ(SW2)は −(minus)、右のスイッチ(SW1)は +(plus)、ボードの「BOOT」と書かれたボタンは Enter です。
「済み」と取り消しは Enter で行います。− と + は、go-han をつないだときに画面を切り替えます。つないでいなければ、ログに出るだけです。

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

Wi-Fi の設定、画面の設定、「済み」は、そのまま残ります。

2026 年 12 月までの版では、`.env.local` に `KYOU_WIFI_SSID` と `KYOU_WIFI_PASSWORD` を書いていました。今の版では使わないので、消してかまいません。書き込んだあとに一度だけ、「5. Wi-Fi を設定する」をしてください。
