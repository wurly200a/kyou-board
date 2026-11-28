#!/usr/bin/env bash
# desc: QEMU のスモークテスト(起動して hello の行が出たら成功。REQ-102)
set -uo pipefail
source "$REPO_ROOT/scripts/lib/builder.sh"
source "$REPO_ROOT/scripts/lib/qemu.sh"
timeout_s="${SIM_TEST_TIMEOUT:-30}"

qemu_prepare || exit 1
echo "expect: \"$KYOU_HELLO_EXPECT\" (timeout ${timeout_s}s)"
echo "--- qemu output"
in_builder "
log=\$(mktemp)
$QEMU_RUN >\"\$log\" 2>&1 &
pid=\$!
rc=1
for i in \$(seq 1 $timeout_s); do
  if grep -qF '$KYOU_HELLO_EXPECT' \"\$log\"; then rc=0; break; fi
  kill -0 \$pid 2>/dev/null || break
  sleep 1
done
kill \$pid 2>/dev/null; wait \$pid 2>/dev/null
cat \"\$log\"
echo '---'
if [ \$rc -eq 0 ]; then echo \"sim-test: PASS (\${i}s)\"; else echo 'sim-test: FAIL (expected line not found)'; fi
exit \$rc
"
