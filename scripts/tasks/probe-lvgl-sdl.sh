#!/usr/bin/env bash
# desc: ビルダーに libsdl2-dev を足した派生イメージを作って測り、LVGL の SDL ウィンドウを開発機の X に出す(phase03 Step 0)
# 引数: 秒数(ウィンドウを開いておく時間、既定 5)。DISPLAY が無ければ SDL の dummy ドライバで動かす
set -euo pipefail
source "$REPO_ROOT/scripts/lib/builder.sh"
secs="${1:-5}"
base="$BUILDER_IMAGE"; tag="kyou-board/probe-builder-sdl:local"
s=$(date +%s)
docker build -q -t "$tag" - <<DOCKERFILE >/dev/null
FROM $base
USER root
RUN apt-get update && apt-get install -y --no-install-recommends libsdl2-dev && rm -rf /var/lib/apt/lists/*
DOCKERFILE
echo "derived image build: $(( $(date +%s) - s ))s"
printf 'base: %s  derived: %s\n' "$(docker image inspect -f '{{.Size}}' "$base" | numfmt --to=iec)" "$(docker image inspect -f '{{.Size}}' "$tag" | numfmt --to=iec)"
docker history --format '{{.Size}}\t{{.CreatedBy}}' "$tag" | head -1 | cut -c1-90
opts="-e SDL_VIDEODRIVER=dummy"
if [[ -n "${DISPLAY:-}" && -d /tmp/.X11-unix ]]; then
  opts="-e DISPLAY=$DISPLAY -v /tmp/.X11-unix:/tmp/.X11-unix"
  [[ -n "${XAUTHORITY:-}" && -f "$XAUTHORITY" ]] && opts="$opts -e XAUTHORITY=/tmp/.Xauthority -v $XAUTHORITY:/tmp/.Xauthority:ro"
fi
echo "docker opts: $opts"
BUILDER_IMAGE="$tag" BUILDER_DOCKER_OPTS="$opts" in_builder '
set -e
b=build/probe/lvgl-sdl
cmake -S scripts/probe/lvgl-host -B $b -G Ninja -DCMAKE_BUILD_TYPE=Release -DPROBE_SDL=ON >/dev/null
cmake --build $b 2>&1 | tail -1
echo "SDL video driver hint: ${SDL_VIDEODRIVER:-(auto)} DISPLAY=${DISPLAY:-}"
$b/probe_lvgl captures/probe-lvgl-host/screen-sdl-build.png '"$secs"'
'
