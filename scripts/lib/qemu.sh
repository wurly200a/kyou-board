#!/usr/bin/env bash
# QEMU(ESP32)でファームウェアを動かすための共通部分。タスクから source して使う(builder.sh の後に)。
#
#   qemu_prepare            build/firmware からフラッシュイメージ build/firmware/qemu_flash.bin を作る
#   QEMU_RUN                コンテナ内で QEMU を起動するコマンド文字列(シリアルとモニタは標準入出力)
#                           画面は仮想 RGB パネル(-display sdl)。SDL_VIDEODRIVER の既定は offscreen(ウィンドウなし)。
#                           -display none ではパネルの更新が終わらず、ファームウェアが止まる(phase03 Step 0 の調査 4)
#   KYOU_DISPLAY_EXPECT     画面を出し終えたときの行(sim-test が screendump を取る合図)
#   KYOU_HELLO_EXPECT       起動ログに出るはずの行(スモークテストの判定に使う)
#   QEMU_DOCKER_OPTS        QEMU を動かすコンテナに付けるオプション(SNTP サーバが一般のユーザーで UDP 123 を開けるため)
#   SNTP_SERVER_RUN         コンテナの中で SNTP サーバを裏で動かすコマンド文字列(QEMU の前に実行する。phase07)
#   SIM_TEST_TIME / SNTP_SERVER_RUN_FIXED   sim-test の固定の時刻(JST。前の晩の知らせの時刻)と、その時刻を返す SNTP サーバ(phase08a・08b。画面の照合を日付に左右されなくする)
#   GOHAN_MOCK_RUN          go-han と天気予報の模擬サーバを裏で動かすコマンド文字列(ポート 8080。答えは $GOHAN_MOCK_STATE の中身で変える。phase11b)
#   GOHAN_MOCK_RUN_FIXED    同じサーバ。天気の発表の日を、sim-test の固定の時刻に合わせる(phase14)
#   KYOU_NET_EXPECT / KYOU_TIME_EXPECT   ネットワークと時刻の同期の行
#
# ネットワーク: QEMU の open_eth(-nic user,model=open_eth。ADR-0005)。ファームウェアは DHCP で 10.0.2.15 を得て、
# 時刻はコンテナの中の SNTP サーバ(QEMU から 10.0.2.2)で合わせる。外のネットワークには頼らない(phase07 Step 0 の決めること 6)
#
# esptool はビルダーの v4 系なので merge_bin(下線区切り)。

QEMU_FLASH_IMG="build/firmware/qemu_flash.bin"
QEMU_RUN="SDL_VIDEODRIVER=\${SDL_VIDEODRIVER:-offscreen} qemu-system-xtensa -machine esp32 -display sdl -serial mon:stdio -nic user,model=open_eth -drive file=$QEMU_FLASH_IMG,if=mtd,format=raw"
KYOU_DISPLAY_EXPECT="kyou-board display: qemu-rgb"
KYOU_HELLO_EXPECT="kyou-board hello target=esp32 version=$(head -1 "$REPO_ROOT/VERSION")"
KYOU_NET_EXPECT="kyou-board net: got ip 10.0.2.15"
KYOU_TIME_EXPECT="kyou-board time: synced "
QEMU_DOCKER_OPTS="--sysctl net.ipv4.ip_unprivileged_port_start=0"
SNTP_SERVER_RUN="python3 -I scripts/lib/sntp_server.py >/tmp/kyou-sntp-server.log 2>&1 &"
GOHAN_MOCK_STATE="/tmp/kyou-gohan-state"
GOHAN_MOCK_RUN="python3 -I scripts/lib/gohan_mock.py 8080 $GOHAN_MOCK_STATE >/tmp/kyou-gohan-mock.log 2>&1 &"
SIM_TEST_TIME="2026-12-16 20:00:00 +0900"
GOHAN_MOCK_RUN_FIXED="${GOHAN_MOCK_RUN/ >/ ${SIM_TEST_TIME%% *} >}"
SNTP_SERVER_RUN_FIXED="python3 -I scripts/lib/sntp_server.py 123 $(date -d "$SIM_TEST_TIME" +%s) >/tmp/kyou-sntp-server.log 2>&1 &"

qemu_prepare() {
  [[ -f "$REPO_ROOT/build/firmware/flash_args" ]] || {
    echo "build/firmware がありません。先に scripts/run.sh build を実行してください" >&2; return 1; }
  in_builder "cd build/firmware && python -m esptool --chip esp32 merge_bin --fill-flash-size 4MB -o qemu_flash.bin @flash_args >/dev/null && ls -l qemu_flash.bin"
}
