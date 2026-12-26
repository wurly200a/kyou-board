# 時計だけを差し替えて、筐体に収めた実機で知らせの写真を撮る(phase10 Step 3)

`photo-clock.patch` は、最初の時刻の同期のあと、もう過ぎた可燃の日(2026-12-22 火)の知らせの時刻に飛ぶ確認用の変更。コミットするソースには当てない。
過ぎた日を使うので、撮影中に「済み」や取り消しをしても、本当の次の知らせには効かない。

| 同期からの経過 | 時刻(JST) | 知らせ |
|---|---|---|
| 0:00〜5:00 | 2026-12-21 19:59:45 から | 前の晩(20:00 から) |
| 5:00〜 | 2026-12-22 5:59:40 から | 当日の朝(6:00〜9:00) |

```bash
git apply scripts/probe/photo-clock/photo-clock.patch
scripts/run.sh build
git checkout -- src/firmware/main     # ソースはすぐ戻す
scripts/run.sh flash && scripts/run.sh monitor
```

確かめたあとは、`scripts/run.sh build` と `flash` で通常のファームウェアに書き戻し、`time: synced` が本当の時刻であることをログで見る。

phase08b の `scripts/probe/fake-clock/fake-clock.patch` は、そのあとの `main.cpp` の変更で当たらなくなった(2026-12-26)。時計の部分(`net.cpp`)は同じ形で、このパッチはそれを日付だけ変えて作り直したもの。
