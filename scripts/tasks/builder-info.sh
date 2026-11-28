#!/usr/bin/env bash
# desc: ビルダーコンテナの確認(イメージ取得、IDF/QEMU のバージョン)
set -euo pipefail
source "$REPO_ROOT/scripts/lib/builder.sh"

echo "BUILDER_IMAGE=$BUILDER_IMAGE"
docker pull "$BUILDER_IMAGE"
in_builder 'idf.py --version || echo "idf.py not found"; \
  (command -v qemu-system-xtensa && qemu-system-xtensa --version) || echo "qemu-system-xtensa not found in image"'
