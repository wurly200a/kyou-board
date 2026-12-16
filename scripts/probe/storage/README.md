# 保存の形式を比べる(phase09 Step 0)

`scripts/run.sh probe-storage` が、`src/` を `build/probe-storage/<形式>/` に写し、`apply.py` で確認用の変更を当ててビルドし、QEMU で動かす。リポジトリのソースは変えない。

- `apply.py`: 「済み」の保存と復元、スタックの使用量のログを足す(`base` はスタックのログだけ)
- `probe_store.hpp`: NVS と、LittleFS + JSON(cJSON)の保存
- `drive.py`: 同じフラッシュイメージのまま QEMU を起動し直し、「済み」と取り消しの復元、壊れた領域での起動を確かめる
