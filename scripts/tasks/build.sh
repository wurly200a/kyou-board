#!/usr/bin/env bash
# desc: ファームウェア(ESP32)をビルドする(build/firmware。ビルダーコンテナ内)
set -euo pipefail
source "$REPO_ROOT/scripts/lib/builder.sh"
# sdkconfig は build/ 側に置き、ソースツリーを汚さない(設定の正は src/firmware/sdkconfig.defaults)
in_builder 'idf.py -C src/firmware -B "$PWD/build/firmware" -D SDKCONFIG="$PWD/build/firmware/sdkconfig" build'
