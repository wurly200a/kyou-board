#!/usr/bin/env bash
# desc: LVGL を QEMU の仮想 RGB パネルに出し、ウィンドウなしで screendump を取る(phase03 Step 0)
# 環境変数 QEMU_DISPLAY: sdl-offscreen(既定。SDL の offscreen ドライバ)/ none(-display none。描画の更新が止まる)
set -euo pipefail
source "$REPO_ROOT/scripts/lib/builder.sh"
out=captures/probe-lvgl-qemu; mkdir -p "$out"
mode="${QEMU_DISPLAY:-sdl-offscreen}"
if [[ $mode == none ]]; then disp="-display none"; else disp="-display sdl"; export_env="SDL_VIDEODRIVER=offscreen"; fi
echo "display mode: $mode"
in_builder '
set -e
b=$PWD/build/probe/lvgl-qemu
s=$(date +%s)
idf.py -C scripts/probe/lvgl-qemu -B $b -D SDKCONFIG=$b/sdkconfig build 2>&1 | grep -E "Downloading|Processing|lvgl|qemu_rgb|error|Error|binary size|bytes" | head -30
echo "build: $(( $(date +%s) - s ))s"
grep -E "^  (lvgl/lvgl|espressif/esp_lcd_qemu_rgb):|^    version:" scripts/probe/lvgl-qemu/dependencies.lock || true
c=$PWD/'"$out"'
cd $b && python -m esptool --chip esp32 merge_bin --fill-flash-size 4MB -o qemu_flash.bin @flash_args >/dev/null
( sleep 12; echo "screendump $c/screen.ppm"; sleep 1; echo quit ) | \
  '"${export_env:-}"' timeout 40 qemu-system-xtensa -machine esp32 '"$disp"' -monitor stdio -serial file:$c/serial.log \
  -drive file=qemu_flash.bin,if=mtd,format=raw >/dev/null 2>$c/qemu.err || true
'
grep -E "probe:|lvgl|LVGL|Warn|Error" "$out/serial.log" | head -10
cat "$out/qemu.err" | head -5
ls -l "$out"/screen.ppm 2>/dev/null && python3 -I - "$out/screen.ppm" "$out/screen.png" <<'PY'
import sys, zlib, struct
d=open(sys.argv[1],'rb').read().split(b'\n',3); w,h=map(int,d[1].split()); px=d[3]
raw=b''.join(b'\0'+px[y*w*3:(y+1)*w*3] for y in range(h))
ch=lambda t,b: struct.pack('>I',len(b))+t+b+struct.pack('>I',zlib.crc32(t+b))
open(sys.argv[2],'wb').write(b'\x89PNG\r\n\x1a\n'+ch(b'IHDR',struct.pack('>IIBBBBB',w,h,8,2,0,0,0))+ch(b'IDAT',zlib.compress(raw))+ch(b'IEND',b''))
print(f"screendump {w}x{h} -> {sys.argv[2]}")
PY
