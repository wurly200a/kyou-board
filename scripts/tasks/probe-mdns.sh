#!/usr/bin/env bash
# desc: 名前(mDNS)で本体を見つけられるかを QEMU で確かめる(phase12b Step 0。先に probe-settings-fw)
set -euo pipefail
source "$REPO_ROOT/scripts/lib/builder.sh"
cd "$REPO_ROOT"
in_builder "timeout 60 python3 -I scripts/probe/settings/mdns.py build/probe/settings"
