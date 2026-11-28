#!/usr/bin/env bash
# QEMU(ESP32)でファームウェアを動かすための共通部分。タスクから source して使う(builder.sh の後に)。
#
#   qemu_prepare            build/firmware からフラッシュイメージ build/firmware/qemu_flash.bin を作る
#   QEMU_RUN                コンテナ内で QEMU を起動するコマンド文字列(-nographic、シリアルは標準出力)
#   KYOU_HELLO_EXPECT       起動ログに出るはずの行(スモークテストの判定に使う)
#
# esptool はビルダーの v4 系なので merge_bin(下線区切り)。

QEMU_FLASH_IMG="build/firmware/qemu_flash.bin"
QEMU_RUN="qemu-system-xtensa -nographic -machine esp32 -drive file=$QEMU_FLASH_IMG,if=mtd,format=raw"
KYOU_HELLO_EXPECT="kyou-board hello target=esp32 version=$(head -1 "$REPO_ROOT/VERSION")"

qemu_prepare() {
  [[ -f "$REPO_ROOT/build/firmware/flash_args" ]] || {
    echo "build/firmware がありません。先に scripts/run.sh build を実行してください" >&2; return 1; }
  in_builder "cd build/firmware && python -m esptool --chip esp32 merge_bin --fill-flash-size 4MB -o qemu_flash.bin @flash_args >/dev/null && ls -l qemu_flash.bin"
}
