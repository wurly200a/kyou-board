#!/usr/bin/env bash
# desc: QEMU のスモークテスト(hello の行が出て、open_eth と手元の SNTP サーバ(固定の時刻 = 前の晩の知らせ)で時刻が同期し、仮想パネルの画面が go-han の予定に知らせの帯を重ねたものになり、+ でゴミ出しの画面に替えて、知らせ → UART の "btn enter press" で済み → もう一度で取り消し の順にコミット済みのスナップショットと一致し、LED のモードと「済み」のログが出て、タスクのスタックの残りが下限以上で、「済み」にして同じフラッシュイメージで起動し直しても「済み」のままで、go-han の模擬サーバから予定を取れ、トークンの違いとサーバの停止を見分けて取り直し、画面を消すと真っ黒になり、消えている間の予定の変更を LED だけで知らせ、最初の Enter で画面が点いて帯が見え、次の Enter で止まり、別の QEMU で画面のループを固まらせると 30 秒で再起動して「済み」が残り、さらに別の QEMU で初期設定の画面とページが出て、誤りを断り、つながらなければ失敗を伝え、設定し直してつながると確認済みになり、もう 1 つ別の QEMU で − と + の長押しが Wi-Fi の保存場所だけを丸ごと消し、もう 1 つ別の QEMU で、出荷時はゴミの日が未設定で、設定画面がログインなしの読み書きを断り、保存した並びが再起動のあとに効き、無効にした機能が画面にも出ず取得もせず、上限いっぱいのゴミの日の表を検査・保存して再起動のあとに使い、メモリやスタックを使い切る入力でも再起動せず、すべて消すと中身が残らず、家のネットワークの中の名前で見つかり、情報の画面が切断と復帰に追いつけば成功。REQ-102、REQ-111、REQ-005、REQ-001、REQ-002、REQ-003、REQ-006、REQ-008、REQ-010、REQ-012、REQ-013、REQ-014、REQ-015、REQ-020、REQ-021)
set -uo pipefail
source "$REPO_ROOT/scripts/lib/builder.sh"
source "$REPO_ROOT/scripts/lib/qemu.sh"
timeout_s="${SIM_TEST_TIMEOUT:-30}"
dump_tries="${SIM_TEST_DUMP_TRIES:-10}"
out=captures/sim-test
# スタックの残りの下限(バイト。U-25、phase09 Step 0 の決めること 6)
stack_min_main="${SIM_TEST_STACK_MIN_MAIN:-2048}"
stack_min_input="${SIM_TEST_STACK_MIN_INPUT:-1024}"
stack_min_gohan="${SIM_TEST_STACK_MIN_GOHAN:-2048}"

qemu_prepare || exit 1
# 比べる相手: コミット済みのスナップショット(今のソースと同じかは snapshot-check が確かめる。ADR-0015)
# SNTP サーバが返す固定の時刻(SIM_TEST_TIME = 2026-12-16 20:00 JST)で描いたもの(phase08a・08b)。
# 見出しの時刻は分までなので、同期から 60 秒のうちに終える(phase08b Step 0 の決めること 5)
home_png=docs/images/screens/meals-garbage.png
notify_png=docs/images/screens/notify-evening.png
done_png=docs/images/screens/done-evening.png
meals_change_png=docs/images/screens/meals-change.png
meals_confirmed_png=docs/images/screens/meals-confirmed.png
mkdir -p "$out" && rm -f "$out"/screen*.p*m "$out"/screen*.png
echo "expect: \"$KYOU_HELLO_EXPECT\", \"$KYOU_DISPLAY_EXPECT\", \"$KYOU_NET_EXPECT\", \"$KYOU_TIME_EXPECT...\" (fixed: $SIM_TEST_TIME),"
echo "  then screen = $notify_png + led blink; \"btn enter press\" -> done, screen = $done_png + led off; again -> undo, screen = $notify_png + led blink; again -> restart -> still done (timeout ${timeout_s}s each)"
echo "--- qemu output"
BUILDER_DOCKER_OPTS="$QEMU_DOCKER_OPTS ${BUILDER_DOCKER_OPTS:-}" in_builder "
$SNTP_SERVER_RUN_FIXED
sntp=\$!
$GOHAN_MOCK_RUN_FIXED
gohan=\$!
tmp=\$(mktemp -d)
# 出荷時の本体は、ゴミの日が未設定(sim_home がそこから始める)。ほかの確認には、見本の表(架空の地域)を保存した本体を使う
cp $QEMU_FLASH_IMG \$tmp/home.bin
{ echo v1; cat src/host/sample_area.rules; } >\$tmp/table.txt
printf 'key,type,encoding,value\nkyou,namespace,,\ntable,file,string,%s\n' \$tmp/table.txt >\$tmp/nvs.csv
python \$IDF_PATH/components/nvs_flash/nvs_partition_generator/nvs_partition_gen.py generate \$tmp/nvs.csv \$tmp/nvs.bin 0x6000 >/dev/null &&
  dd if=\$tmp/nvs.bin of=$QEMU_FLASH_IMG bs=4096 seek=9 conv=notrunc status=none || { echo 'sim-test: FAIL (the sample table)'; exit 1; }
# 固まったときの再起動(REQ-021)。30 秒待つので、写しのイメージと別の QEMU で、並べて動かす
cp $QEMU_FLASH_IMG \$tmp/hang.bin
REPO_ROOT=\$PWD bash scripts/lib/sim_hang.sh \$tmp/hang.bin \$tmp >\$tmp/hang.result 2>&1 &
hang=\$!
# 初期設定のページ(REQ-012)。これも別の QEMU で並べて動かす
cp $QEMU_FLASH_IMG \$tmp/setup.bin
python3 -I scripts/lib/sim_setup.py '$QEMU_RUN' $QEMU_FLASH_IMG \$tmp/setup.bin \$tmp >\$tmp/setup.result 2>&1 &
setup=\$!
# 初期設定に戻す長押し(REQ-013)。これも別の QEMU で並べて動かす
# 天気(REQ-017)は、出荷時の状態に地域と雨の条件だけを保存した本体で、そのあとに確かめる(同時に動かす QEMU を増やさない)
for meals in off on; do
  img=\$tmp/weather-\$meals.bin; cp \$tmp/home.bin \$img
  printf 'key,type,encoding,value\nkyou,namespace,,\nweather,data,string,v1 130000 130010 44132\nrain,data,string,v1 pop=50 evening=20:00 morning=06:00-09:00\nfeatures,data,string,v1 weather=on meals=%s garbage=on\n' \$meals >\$tmp/weather.csv
  python \$IDF_PATH/components/nvs_flash/nvs_partition_generator/nvs_partition_gen.py generate \$tmp/weather.csv \$tmp/weather-nvs.bin 0x6000 >/dev/null &&
    dd if=\$tmp/weather-nvs.bin of=\$img bs=4096 seek=9 conv=notrunc status=none || { echo 'sim-test: FAIL (the weather settings)'; exit 1; }
done
{ python3 -I scripts/lib/sim_reset.py '$QEMU_RUN' $QEMU_FLASH_IMG \$tmp/reset.bin \$tmp >\$tmp/reset.result 2>&1; a=\$?
  python3 -I scripts/lib/sim_weather.py '$QEMU_RUN' $QEMU_FLASH_IMG \$tmp/weather-off.bin \$tmp/weather-on.bin \$tmp $GOHAN_MOCK_STATE >\$tmp/weather.result 2>&1 && [ \$a -eq 0 ]; } &
reset=\$!
# 機能の並びの設定(REQ-008)、家のネットワークでの名前と、情報の画面(REQ-014)。これも別の QEMU で並べて動かす
python3 -I scripts/lib/sim_home.py '$QEMU_RUN' $QEMU_FLASH_IMG \$tmp/home.bin \$tmp >\$tmp/home.result 2>&1 &
home=\$!
logs=''; mon=/tmp/kyou-qemu-mon-\$\$.sock
# シリアルの入力: 標準入力を FIFO にして、ボタンのコマンドを書き込む(phase05 Step 0 の調査 1)
fifo=/tmp/kyou-qemu-in-\$\$; rm -f \$fifo; mkfifo \$fifo
boot() { # boot <名前>: QEMU を起動する(2 回目も同じフラッシュイメージ)。ログは起動ごとに分ける
  log=\$tmp/\$1.log; logs=\"\$logs \$log\"; rm -f \$mon
  $QEMU_RUN -monitor unix:\$mon,server,nowait <\$fifo >\"\$log\" 2>&1 &
  pid=\$!
  exec 3>\$fifo
}
restart_sntp() {
  kill \$sntp; wait \$sntp 2>/dev/null
  $SNTP_SERVER_RUN_FIXED
  sntp=\$!
}
halt() { kill \$pid 2>/dev/null; wait \$pid 2>/dev/null; exec 3>&-; }
wait_for() { # wait_for <文字列> [回数]: ログにその回数(既定 1)出るまで待つ
  for i in \$(seq 1 $timeout_s); do
    [ \"\$(grep -cF \"\$1\" \"\$log\")\" -ge \"\${2:-1}\" ] && return 0
    kill -0 \$pid 2>/dev/null || return 1
    sleep 1
  done
  return 1
}
# screen_is <名前> <スナップショット>: 画面を取り、スナップショットと一致するまで取り直す(最大 $dump_tries 回)。
# 画面を出し終えたあとでも、CI では screendump が真っ黒のことがある(約 2 割。phase03 close の #41 ほか)。
# 250 ms ごとに描き直すので、ボタンのあとの画面も 1 秒おきの取り直しで追いつく
tries=''
screen_is() {
  for try in \$(seq 1 $dump_tries); do
    rm -f $out/\$1.ppm
    python3 -I -c \"import socket,sys; s=socket.socket(socket.AF_UNIX); s.connect(sys.argv[1]); s.sendall(b'screendump ' + sys.argv[2].encode() + b'\\n')\" \$mon \$PWD/$out/\$1.ppm
    for i in \$(seq 1 10); do [ -s $out/\$1.ppm ] && break; sleep 1; done
    if [ -s $out/\$1.ppm ] && python3 -I scripts/lib/screen_compare.py $out/\$1.ppm \$2 $out/\$1.png > \$tmp/cmp.\$1; then
      tries=\"\$tries \$1:\$try\"; return 0
    fi
    sleep 1
  done
  return 1
}
# ファームウェアは残りの最小が減るたびに出すので、最後の行を見る
stack_ok() {
  stack=\$(grep -a 'kyou-board stack: free main ' \"\$log\" | tail -1 | tr -d '\r')
  set -- \$stack
  [ \"\${5:-0}\" -ge $stack_min_main ] && [ \"\${7:-0}\" -ge $stack_min_input ] && [ \"\${9:-0}\" -ge $stack_min_gohan ] && return 0
  echo \"sim-test: stack below the floor (main $stack_min_main, input $stack_min_input, gohan $stack_min_gohan): \${stack:-no stack line}\" >&2
  return 1
}
send() { printf '%s\\n' \"\$1\" >&3; }
tap() { send \"btn \$1 press\"; send \"btn \$1 release\"; }
# 知らせか「済み」が変わってから 1 秒は Enter を受けない(phase11a)ので、待ってから押す
enter() { sleep 2; send 'btn enter press'; }
gohan_fetch() { echo \"\$1\" >$GOHAN_MOCK_STATE; send 'gohan fetch'; wait_for \"\$2\" \"\${3:-1}\"; }
rc=1; step=hello; boot first
if wait_for '$KYOU_HELLO_EXPECT'; then
  step=display
  if wait_for '$KYOU_DISPLAY_EXPECT' && { step=time; wait_for '$KYOU_NET_EXPECT' && wait_for '$KYOU_TIME_EXPECT'; }; then
    # 同期のあと、画面は「時刻を合わせています」から前の晩の知らせに変わり、LED が点滅を始める
    step=notify; screen_is 0-home $home_png && wait_for 'kyou-board led: blink' 1 &&
    tap plus && wait_for 'kyou-board page: 2/3' && screen_is 1-notify $notify_png &&
    { step=done; enter; wait_for 'kyou-board input: enter press (uart)' && wait_for 'kyou-board reminder: done 2026-12-17' &&
      wait_for 'kyou-board led: off' 1 && screen_is 2-done $done_png; } &&
    { step=undo; enter; wait_for 'kyou-board input: enter press (uart)' 2 && wait_for 'kyou-board reminder: undo 2026-12-17' &&
      wait_for 'kyou-board led: blink' 2 && screen_is 3-undo $notify_png; } &&
    { step=stack; stack_ok; } &&
    # 再起動(REQ-006): SNTP サーバも起動し直して、時刻を固定の時刻に戻す(見出しの分が進まないように)。もう一度「済み」にして止め、同じフラッシュイメージで起動し直す。書いてからログに出すので、ログのあとなら止めてよい
    { step=restart; enter; wait_for 'kyou-board reminder: done 2026-12-17' 2 && halt && restart_sntp && boot second &&
      wait_for 'kyou-board storage: restored done 2026-12-17' && wait_for '$KYOU_TIME_EXPECT' && tap plus && wait_for 'kyou-board page: 2/3' && screen_is 4-restored $done_png &&
      ! grep -qF 'kyou-board led: blink' \"\$log\"; } &&
    # go-han(REQ-010): 起動して取れている。答えを変えて、すぐ取るコマンドで取り直す
    { step=gohan; tap minus && wait_for 'kyou-board page: 1/3' && wait_for 'kyou-board gohan: fetched in ' &&
      gohan_fetch denied 'kyou-board gohan: failed (denied)' && gohan_fetch down 'kyou-board gohan: failed (http 503)' &&
      gohan_fetch plan 'kyou-board gohan: fetched in ' 2; } &&
    # 変更の知らせ(REQ-011): 予定が変わると、ふだんの画面(go-han)の帯と LED で知らせ、Enter で止まる
    # 画面の自動消灯(REQ-020): 消えている間の変更は LED だけで知らせる。最初の Enter は画面を点けるだけで、確認しない
    { step=screen-off; send 'screen off' && wait_for 'kyou-board screen: off' && screen_is 5-off black; } &&
    { step=meals; gohan_fetch change 'kyou-board meals: 1 unconfirmed' && wait_for 'kyou-board led: blink' &&
      screen_is 6-still-off black && send 'btn enter press' && wait_for 'kyou-board screen: on' &&
      screen_is 7-meals $meals_change_png &&
      ! grep -qF 'kyou-board meals: confirmed' \"\$log\" && enter && wait_for 'kyou-board meals: confirmed 1' &&
      wait_for 'kyou-board led: off' && screen_is 8-confirmed $meals_confirmed_png && stack_ok; } && rc=0
  fi
fi
wait \$hang || { [ \$rc -eq 0 ] && step=hang; rc=1; }
wait \$setup || { [ \$rc -eq 0 ] && step=setup; rc=1; }
wait \$reset || { [ \$rc -eq 0 ] && step=reset-or-weather; rc=1; }
wait \$home || { [ \$rc -eq 0 ] && step=home; rc=1; }
for l in \$tmp/hang-*.log \$tmp/setup-*.log \$tmp/reset-*.log \$tmp/weather-*.log \$tmp/home-*.log; do echo \"=== \$(basename \$l)\"; cat \$l; done; cat \$tmp/hang.result \$tmp/setup.result \$tmp/reset.result \$tmp/weather.result \$tmp/home.result
halt; kill \$gohan; rm -f \$fifo
for l in \$logs; do echo \"=== \$(basename \$l)\"; cat \$l; done
echo '---'
cat \$tmp/cmp.* 2>/dev/null
cat /tmp/kyou-sntp-server.log /tmp/kyou-gohan-mock.log
if [ \$rc -ne 0 ]; then echo \"sim-test: FAIL (\$step)\"; exit 1; fi
echo \"sim-test: PASS (time synced over open_eth; screens matched (name:screendump try):\$tries; done and undo from uart switched the led; done survived a restart; plans fetched from the go-han mock; with the screen off a changed plan only blinked the led, the first enter lit the screen and the second confirmed; \$stack)\"
"
