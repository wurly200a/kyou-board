#!/usr/bin/env bash
# desc: QEMU のスモークテスト(hello の行が出て、open_eth と手元の SNTP サーバ(固定の時刻)で時刻が同期し、仮想パネルのリマインダーの画面がコミット済みのスナップショットと一致し、UART から送ったボタンの押下で LED のログが出れば成功。REQ-102、REQ-111、REQ-005、REQ-001)
set -uo pipefail
source "$REPO_ROOT/scripts/lib/builder.sh"
source "$REPO_ROOT/scripts/lib/qemu.sh"
timeout_s="${SIM_TEST_TIMEOUT:-30}"
dump_tries="${SIM_TEST_DUMP_TRIES:-10}"
out=captures/sim-test

qemu_prepare || exit 1
# 比べる相手: コミット済みのスナップショット(今のソースと同じかは snapshot-check が確かめる。ADR-0015)
# リマインダーの画面は、SNTP サーバが返す固定の時刻(SIM_TEST_TIME = 2026-12-16 15:00 JST)で描いたもの(phase08a)
expect_png=docs/images/screens/today-tomorrow.png
mkdir -p "$out" && rm -f "$out"/screen.*
input_send="btn press"
input_expect=("kyou-board input: button press (uart)" "kyou-board led: on")
echo "expect: \"$KYOU_HELLO_EXPECT\", \"$KYOU_DISPLAY_EXPECT\", \"$KYOU_NET_EXPECT\", \"$KYOU_TIME_EXPECT...\" (fixed: $SIM_TEST_TIME), then the screen = $expect_png, then after \"$input_send\": ${input_expect[*]} (timeout ${timeout_s}s)"
echo "--- qemu output"
BUILDER_DOCKER_OPTS="$QEMU_DOCKER_OPTS ${BUILDER_DOCKER_OPTS:-}" in_builder "
$SNTP_SERVER_RUN_FIXED
log=\$(mktemp); mon=/tmp/kyou-qemu-mon-\$\$.sock
# シリアルの入力: 標準入力を FIFO にして、ボタンのコマンドを書き込む(phase05 Step 0 の調査 1)
fifo=/tmp/kyou-qemu-in-\$\$; rm -f \$fifo; mkfifo \$fifo
$QEMU_RUN -monitor unix:\$mon,server,nowait <\$fifo >\"\$log\" 2>&1 &
pid=\$!
exec 3>\$fifo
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
  if wait_for '$KYOU_DISPLAY_EXPECT' && { step=time; wait_for '$KYOU_NET_EXPECT' && wait_for '$KYOU_TIME_EXPECT'; }; then
    step=screen
    # 同期のあと、画面は「時刻を合わせています」からリマインダーの画面に変わる(250 ms ごとに描き直す。phase08a)
    # 画面を出し終えた行のあとでも、CI では screendump が真っ黒のことがある(約 2 割。phase03 close の #41 ほか)。
    # 1 秒おきに取り直し、スナップショットと一致したら成功(最大 $dump_tries 回)。何回目で一致したかを出す
    for try in \$(seq 1 $dump_tries); do
      rm -f $out/screen.ppm
      python3 -I -c \"import socket,sys; s=socket.socket(socket.AF_UNIX); s.connect(sys.argv[1]); s.sendall(b'screendump ' + sys.argv[2].encode() + b'\\n')\" \$mon \$PWD/$out/screen.ppm
      for i in \$(seq 1 10); do [ -s $out/screen.ppm ] && break; sleep 1; done
      if [ -s $out/screen.ppm ] && python3 -I scripts/lib/screen_compare.py $out/screen.ppm $expect_png $out/screen.png > \$log.cmp; then
        rc=0; break
      fi
      sleep 1
    done
    if [ \$rc -eq 0 ]; then
      rc=1; step=input
      printf '%s\\n' '$input_send' >&3
      wait_for '${input_expect[0]}' && wait_for '${input_expect[1]}' && rc=0
    fi
  fi
fi
kill \$pid 2>/dev/null; wait \$pid 2>/dev/null
exec 3>&-; rm -f \$fifo
cat \"\$log\"
echo '---'
[ -f \$log.cmp ] && cat \$log.cmp
cat /tmp/kyou-sntp-server.log
if [ \$rc -ne 0 ]; then echo \"sim-test: FAIL (\$step)\"; exit 1; fi
echo \"sim-test: PASS (time synced over open_eth; reminder screen matched on screendump \$try of $dump_tries; button press from uart lit the led)\"
"
