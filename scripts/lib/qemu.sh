#!/usr/bin/env bash
# QEMU(ESP32)でファームウェアを動かすための共通部分。タスクから source して使う(builder.sh の後に)。
#
#   qemu_prepare            build/firmware からフラッシュイメージ build/firmware/qemu_flash.bin を作る
#   QEMU_RUN                コンテナ内で QEMU を起動するコマンド文字列(シリアルとモニタは標準入出力)
#                           画面は仮想 RGB パネル(-display sdl)。SDL_VIDEODRIVER の既定は offscreen(ウィンドウなし)。
#                           -display none ではパネルの更新が終わらず、ファームウェアが止まる(phase03 Step 0 の調査 4)
#   KYOU_DISPLAY_EXPECT     画面を出し終えたときの行(sim-test が screendump を取る合図)
#   KYOU_HELLO_EXPECT       起動ログに出るはずの行(スモークテストの判定に使う)
#
# esptool はビルダーの v4 系なので merge_bin(下線区切り)。

QEMU_FLASH_IMG="build/firmware/qemu_flash.bin"
QEMU_RUN="SDL_VIDEODRIVER=\${SDL_VIDEODRIVER:-offscreen} qemu-system-xtensa -machine esp32 -display sdl -serial mon:stdio -drive file=$QEMU_FLASH_IMG,if=mtd,format=raw"
KYOU_DISPLAY_EXPECT="kyou-board display: qemu-rgb"
KYOU_HELLO_EXPECT="kyou-board hello target=esp32 version=$(head -1 "$REPO_ROOT/VERSION")"

qemu_prepare() {
  [[ -f "$REPO_ROOT/build/firmware/flash_args" ]] || {
    echo "build/firmware がありません。先に scripts/run.sh build を実行してください" >&2; return 1; }
  in_builder "cd build/firmware && python -m esptool --chip esp32 merge_bin --fill-flash-size 4MB -o qemu_flash.bin @flash_args >/dev/null && ls -l qemu_flash.bin"
}
