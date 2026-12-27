# 時計だけを差し替えて、実機で知らせを確かめる(phase08b)

`fake-clock.patch` は、最初の時刻の同期のあと、決めた時刻に飛ぶ確認用の変更。コミットするソースには当てない。

| 同期からの経過 | 時刻(JST) |
|---|---|
| 0:00〜 | 2026-12-16 19:59:45 から(前の晩。対象は 12/17 の資源・枝木) |
| 5:00〜 | 2026-12-18 5:59:45 から(当日の朝。対象は 12/18 の可燃) |

朝は別の収集日にしてあるので、前の晩を「済み」のままにしても、朝の知らせが出る。電源を入れ直すと最初から始まる。

phase11a で今の形にした(前の晩に「済み」にした翌朝は知らせないことを見る前の形と、スタックを出す変更は、git の履歴の phase08b の版にある)。

```bash
git apply scripts/probe/fake-clock/fake-clock.patch
scripts/run.sh build
git checkout -- src/firmware/main     # ソースはすぐ戻す
scripts/run.sh sim                    # 先に QEMU で試す(実機は flash と monitor)
```

確かめたあとは、`scripts/run.sh build` と `flash` で通常のファームウェアに書き戻す。
