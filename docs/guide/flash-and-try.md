# 書き込んで、試す

[ガイドの最初に戻る](README.md) / 前: [組み立てる](assemble.md)

コマンドは、Ubuntu の「端末」で 1 行ずつ実行します。

## 1. ソースを取ってくる

```bash
git clone https://github.com/wurly200a/kyou-board.git
cd kyou-board
```

このあとのコマンドは、すべてこの `kyou-board` のフォルダーで実行します。

## 2. ビルドする

```bash
scripts/run.sh build
```

最初の 1 回は、ビルド用のイメージを取ってくるので時間がかかります。最後に `Project build complete.` と出れば成功です。

## 3. 書き込む

ESP32 とパソコンを USB ケーブルでつなぎます。ボードの赤い LED がつきます。

```bash
scripts/run.sh flash
```

**ボードに今入っているプログラムは、上書きされて消えます。** 最後に `flash: done` と出れば成功です。

## 4. 試す

書き込みが終わると、自動で動き始めます。画面に、枠と次の 3 行が出れば成功です。

```
kyou-board
v0.1.0
128x64 LVGL
```

<img src="../images/screens/placeholder.png" width="384" alt="画面に出る内容">

次からは、USB をつなぐだけで同じ画面が出ます。

## ログを見る

画面が出ないときなど、ボードが何をしているかを見られます。

```bash
scripts/run.sh monitor          # 見始める(ボードは再起動する)
tail -f logs/monitor.log        # 表示する。終わるときは Ctrl+C
scripts/run.sh stop monitor     # 見るのをやめる
```

うまく動いていると、次の 2 行が出ます。

```
kyou-board hello target=esp32 version=0.1.0
kyou-board display: oled ssd1306 i2c 0x3c (scl=22 sda=23)
```

うまくいかないときは、[困ったとき](README.md#困ったとき)を見てください。

## 新しい版にする

```bash
git pull
scripts/run.sh build
scripts/run.sh flash
```
