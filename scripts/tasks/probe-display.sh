#!/usr/bin/env bash
# desc: 表示まわりの調査(phase03 Step 0): ビルダーの SDL2・QEMU の表示・PNG の道具、開発機の表示環境
set -uo pipefail
source "$REPO_ROOT/scripts/lib/builder.sh"

echo "== dev host display: DISPLAY=${DISPLAY:-} WAYLAND_DISPLAY=${WAYLAND_DISPLAY:-} XDG_SESSION_TYPE=${XDG_SESSION_TYPE:-}"
ls -l /tmp/.X11-unix 2>/dev/null || echo "no /tmp/.X11-unix"

in_builder '
echo "== os"; head -2 /etc/os-release
echo "== sdl2 dev"; pkg-config --modversion sdl2 2>/dev/null || echo "sdl2 dev (pkg-config) not found"
ls /usr/include/SDL2/SDL.h 2>/dev/null || echo "SDL.h not found"
echo "== sdl2 runtime"; ldconfig -p | grep -i sdl || echo "no libSDL in ldconfig"
echo "== png tools"; for t in convert magick pngcrush optipng; do printf "%-10s " $t; command -v $t || echo "-"; done
python3 -c "import PIL; print(\"PIL\", PIL.__version__)" 2>/dev/null || echo "PIL not found"
pkg-config --modversion libpng zlib 2>/dev/null || echo "libpng/zlib dev not found via pkg-config"
ls /usr/include/zlib.h /usr/include/png.h 2>/dev/null
echo "== apt as root possible?"; id -u
echo "== qemu"
Q=$(command -v qemu-system-xtensa); echo "qemu=$Q"; $Q --version | head -1
echo "-- display backends"; $Q -display help 2>&1 | head -20
echo "-- machines"; $Q -machine help 2>&1 | grep -i esp
echo "-- devices (lcd/rgb/display)"; $Q -machine esp32 -device help 2>&1 | grep -iE "lcd|rgb|display|fb" || echo "none matched"
echo "-- esp32 machine properties"; $Q -machine esp32,help 2>&1 | head -30
echo "== idf component manager"; idf.py --version; python3 -m idf_component_manager --help >/dev/null 2>&1 && echo "component manager ok"
echo "== network from container"; (git ls-remote --tags https://github.com/lvgl/lvgl.git "v9.*" 2>/dev/null | grep -v "\^{}" | awk -F/ "{print \$3}" | sort -V | tail -5) || echo "no network"
'
