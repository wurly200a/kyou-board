---
id: ADR-0023
title: パーティション表をリポジトリに持ち、アプリの領域を 2 MB にする
status: accepted
date: 2026-12-13
reqs: [REQ-005]
supersedes:
---

## 背景

phase07 でネットワーク(Wi-Fi、QEMU の open_eth、SNTP)を足す([REQ-005](../requirements/REQ-005.md))。試し用のファームウェアで測ると、ネットワークでアプリが約 653 KB 増える。
今のアプリは約 503 KB で、足すと約 1.16 MB(推定)になる。ESP-IDF の既定のパーティション表(single app)はアプリの領域が 1 MB なので入らない(`docs/results/phase07.md` の調査 2)。
フラッシュは 4 MB(ESP32-WROVER-E。QEMU のフラッシュイメージも 4 MB)。

## 選択肢

1. パーティション表をリポジトリに持ち、アプリの領域を 2 MB にする — phase09 の保存と M2 の OTA のために約 1.9 MB を残せる / 表を自分で保つ
2. アプリの領域を 4 MB 近くまで広げる — 当面は余裕がある / phase09 で表を作り直す
3. ESP-IDF の「single app large」(1.5 MB) — 表を持たずに済む / 余裕が小さい(1.16 MB の見込みに対して)

## 決定

1。`src/firmware/partitions.csv`: `nvs`(24 KB)、`phy_init`(4 KB)、`factory`(2 MB、0x10000 から)。`nvs` と `phy_init` は既定と同じ位置と大きさ。
`sdkconfig.defaults` で `CONFIG_PARTITION_TABLE_CUSTOM=y`(wurly200a の同意、会話、2026-12-13。phase07 Step 0)。

## 理由と影響

- 0x210000 から後ろ(約 1.9 MB)は空けておき、phase09(保存の形式、LittleFS など)と M2(OTA は 2 つのアプリの領域が要る)で使い道を決める。そのときに表を変える。
- 実機は、次の `scripts/run.sh flash` でパーティション表も書き直す(`flash_args` にパーティション表が入っている)。`nvs` の位置は変わらない。
- `sdkconfig.defaults` を変えても、手元の `build/firmware/sdkconfig` があるとその値が勝つ。`scripts/run.sh build` は、defaults の方が新しければ sdkconfig を作り直す。
