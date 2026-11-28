#!/usr/bin/env bash
# desc: ホスト用にビルドする(build/host。ビルダーコンテナ内)
set -euo pipefail
source "$REPO_ROOT/scripts/lib/builder.sh"
in_builder 'cmake -S host -B build/host -G Ninja -DCMAKE_BUILD_TYPE=Debug && cmake --build build/host'
