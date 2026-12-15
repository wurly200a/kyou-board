# 時計だけを差し替えて、実機で知らせを確かめる(phase08b)

`fake-clock.patch` は、最初の時刻の同期のあと、決めた時刻に飛ぶ確認用の変更と、`app_main` のスタックの使用量をログに出す変更。コミットするソースには当てない。

| 同期からの経過 | 時刻(JST) |
|---|---|
| 0:00〜 | 2026-12-16 19:59:45 から |
| 2:30〜 | 2026-12-16 23:59:40 から |
| 3:30〜 | 2026-12-17 5:59:40 から |

```bash
git apply scripts/probe/fake-clock/fake-clock.patch
scripts/run.sh build
git checkout -- src/firmware/main     # ソースはすぐ戻す
scripts/run.sh sim                    # 先に QEMU で試す(実機は flash と monitor)
```

確かめたあとは、`scripts/run.sh build` と `flash` で通常のファームウェアに書き戻す。
