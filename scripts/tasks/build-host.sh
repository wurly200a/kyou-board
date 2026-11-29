#!/usr/bin/env bash
# desc: ホスト用にビルドする(build/host。ビルダーに SDL2 を足したコンテナ内、ADR-0014)
set -euo pipefail
source "$REPO_ROOT/scripts/lib/builder.sh"
in_host_builder 'cmake -S src/host -B build/host -G Ninja -DCMAKE_BUILD_TYPE=Debug && cmake --build build/host'
