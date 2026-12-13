#!/usr/bin/env bash
# desc: QEMU のファームウェアの時刻を、固定の時刻を返す SNTP サーバで決められるかを確かめる(phase08 Step 0。今の main のファームウェア)
set -uo pipefail
source "$REPO_ROOT/scripts/lib/builder.sh"
source "$REPO_ROOT/scripts/lib/qemu.sh"
qemu_prepare >/dev/null || exit 1
out=captures/probe-fixed-time; mkdir -p "$out"
fixed=$(date -d "2026-12-16 20:59:50 +0900" +%s)
echo "fixed: 2026-12-16 20:59:50 JST ($fixed)"
BUILDER_DOCKER_OPTS="$QEMU_DOCKER_OPTS" in_builder "
python3 -I scripts/probe/fixed-time/sntp_fixed.py 123 $fixed >/tmp/s.log 2>&1 &
(sleep 25) | timeout 25 env $QEMU_RUN > $out/qemu.log 2>&1
grep -a 'kyou-board time' $out/qemu.log; cat /tmp/s.log"
