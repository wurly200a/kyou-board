# 境界の確認用サンプル(phase02 Step 0)

日本語の長い段落の折り返しと禁則処理を確かめる。「括弧」や、句読点。が行頭に来ないこと、半角英数字 ESP32-DevKitC-VE や `scripts/run.sh doc` が混ざっても間隔が自然であること、長い URL https://github.com/wurly200a/kyou-board/blob/main/docs/architecture/08-build-test-ci.md が枠からはみ出さないことを見る。

| 列A | 長い日本語の説明が入る列 | 値 |
|---|---|---|
| REQ-108 | 分割した Markdown の設計書を 1 つの PDF にし、CI の成果物と Release で管理する。セルの中で折り返されること | planned |
| REQ-101 | 短い | verified |

```sh
scripts/run.sh doc && echo "とても長いコマンドラインがコードブロックの幅を超えたときに折り返されるか、はみ出すかを確認するための行です"
```

- 箇条書き 1
  - 入れ子の箇条書き(日本語)
