#!/usr/bin/env bash
# desc: ファームウェア(ESP32)をビルドする(build/firmware。ビルダーコンテナ内)
set -euo pipefail
source "$REPO_ROOT/scripts/lib/builder.sh"
# sdkconfig は build/ 側に置き、ソースツリーを汚さない(設定の正は src/firmware/sdkconfig.defaults)
# ESP-IDF は、すでにある sdkconfig の値を sdkconfig.defaults より優先する。defaults を変えたら sdkconfig を作り直す
# (phase07 Step 2: パーティション表の設定が手元の古い sdkconfig に負けて反映されなかった)
cfg="$REPO_ROOT/build/firmware/sdkconfig"
if [[ -f "$cfg" && "$REPO_ROOT/src/firmware/sdkconfig.defaults" -nt "$cfg" ]]; then
  echo "build: src/firmware/sdkconfig.defaults が build/firmware/sdkconfig より新しいので、sdkconfig を作り直す"
  rm -f "$cfg"
fi
in_builder 'idf.py -C src/firmware -B "$PWD/build/firmware" -D SDKCONFIG="$PWD/build/firmware/sdkconfig" build'
