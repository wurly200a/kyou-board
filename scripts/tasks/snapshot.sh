#!/usr/bin/env bash
# desc: 画面スナップショット(PNG)を build/doc/screens/ に出す(REQ-111。ホストで描画、ビルダーコンテナ内)
set -euo pipefail
source "$REPO_ROOT/scripts/lib/builder.sh"
"$REPO_ROOT/scripts/tasks/build-host.sh"
in_builder 'mkdir -p build/doc/screens && build/host/kyou-snapshot build/doc/screens'
