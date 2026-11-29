#!/usr/bin/env bash
# desc: QEMU のスモークテスト(hello の行が出て、仮想パネルの画面がホストのスナップショットと一致すれば成功。REQ-102、REQ-111)
set -uo pipefail
source "$REPO_ROOT/scripts/lib/builder.sh"
source "$REPO_ROOT/scripts/lib/qemu.sh"
timeout_s="${SIM_TEST_TIMEOUT:-30}"
dump_tries="${SIM_TEST_DUMP_TRIES:-10}"
out=captures/sim-test

qemu_prepare || exit 1
# 比べる相手: ホストで描いた同じ画面(build/doc/screens/placeholder.png)
"$REPO_ROOT/scripts/tasks/snapshot.sh" || exit 1
mkdir -p "$out" && rm -f "$out"/screen.*
echo "expect: \"$KYOU_HELLO_EXPECT\", then \"$KYOU_DISPLAY_EXPECT\" (timeout ${timeout_s}s)"
echo "--- qemu output"
in_builder "
log=\$(mktemp); mon=/tmp/kyou-qemu-mon-\$\$.sock
$QEMU_RUN -monitor unix:\$mon,server,nowait >\"\$log\" 2>&1 &
pid=\$!
wait_for() { # wait_for <文字列>: ログに出るまで待つ
  for i in \$(seq 1 $timeout_s); do
    grep -qF \"\$1\" \"\$log\" && return 0
    kill -0 \$pid 2>/dev/null || return 1
    sleep 1
  done
  return 1
}
rc=1; step=hello
if wait_for '$KYOU_HELLO_EXPECT'; then
  step=display
  if wait_for '$KYOU_DISPLAY_EXPECT'; then
    step=screen
    # 画面を出し終えた行のあとでも、CI では screendump が真っ黒のことがある(約 2 割。phase03 close の #41 ほか)。
    # 1 秒おきに取り直し、スナップショットと一致したら成功(最大 $dump_tries 回)。何回目で一致したかを出す
    for try in \$(seq 1 $dump_tries); do
      rm -f $out/screen.ppm
      python3 -I -c \"import socket,sys; s=socket.socket(socket.AF_UNIX); s.connect(sys.argv[1]); s.sendall(b'screendump ' + sys.argv[2].encode() + b'\\n')\" \$mon \$PWD/$out/screen.ppm
      for i in \$(seq 1 10); do [ -s $out/screen.ppm ] && break; sleep 1; done
      if [ -s $out/screen.ppm ] && python3 -I scripts/lib/screen_compare.py $out/screen.ppm build/doc/screens/placeholder.png $out/screen.png > \$log.cmp; then
        rc=0; break
      fi
      sleep 1
    done
  fi
fi
kill \$pid 2>/dev/null; wait \$pid 2>/dev/null
cat \"\$log\"
echo '---'
[ -f \$log.cmp ] && cat \$log.cmp
if [ \$rc -ne 0 ]; then echo \"sim-test: FAIL (\$step)\"; exit 1; fi
echo \"sim-test: PASS (screen matched on screendump \$try of $dump_tries)\"
"
