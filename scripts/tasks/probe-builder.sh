#!/usr/bin/env bash
# desc: ビルダーイメージの中身を調べる(phase01 Step 0: QEMU・ホスト用ツール・ユーザー権限)
set -uo pipefail
source "$REPO_ROOT/scripts/lib/builder.sh"

echo "== image"
docker image inspect "$BUILDER_IMAGE" --format 'id={{.Id}} created={{.Created}} user={{.Config.User}} entrypoint={{.Config.Entrypoint}} cmd={{.Config.Cmd}}'
docker image inspect "$BUILDER_IMAGE" --format '{{range .Config.Env}}{{println .}}{{end}}'
docker image inspect "$BUILDER_IMAGE" --format '{{json .Config.Labels}}'

in_builder '
echo "== whoami: $(id)"
echo "== IDF_PATH=${IDF_PATH:-} IDF_TOOLS_PATH=${IDF_TOOLS_PATH:-}"
echo "== os"; head -2 /etc/os-release
echo "== host tools"
for t in cmake ninja gcc g++ clang make git python3 pkg-config esptool.py; do
  printf "%-12s " "$t"; (command -v $t >/dev/null && $t --version 2>&1 | head -1) || echo "not found"
done
echo "== gtest"; ls /usr/include/gtest 2>/dev/null | head -3 || true; ls /usr/lib/*/libgtest* /usr/src/googletest 2>/dev/null | head -5 || echo "gtest not found"
echo "== sdl2"; (pkg-config --modversion sdl2 2>/dev/null) || echo "sdl2 not found"
echo "== qemu in idf tools"
ls -d "${IDF_TOOLS_PATH:-$HOME/.espressif}"/tools/qemu* 2>/dev/null || echo "no qemu dir under IDF_TOOLS_PATH"
python3 "$IDF_PATH/tools/idf_tools.py" list 2>/dev/null | grep -A3 -i qemu || true
echo "== qemu runtime libs"; for l in libSDL2-2.0.so.0 libslirp.so.0 libgcrypt.so.20 libglib-2.0.so.0 libpixman-1.so.0; do printf "%-20s " $l; ldconfig -p | grep -q "$l" && echo ok || echo missing; done
echo "== writable tools path?"; touch "${IDF_TOOLS_PATH:-/opt/esp}/.probe" 2>/dev/null && echo writable && rm -f "${IDF_TOOLS_PATH:-/opt/esp}/.probe" || echo "not writable as this user"
echo "== sudo"; (command -v sudo && sudo -n true 2>&1 | head -1) || echo "no sudo"
'
echo "== host serial devices"
devs=$(ls /dev/ttyUSB* /dev/ttyACM* 2>/dev/null)
if [[ -n "$devs" ]]; then ls -l $devs; else echo "no serial device on host"; fi
echo "host user groups: $(id -nG)  dialout gid: $(getent group dialout | cut -d: -f3)"
for d in $devs; do
  echo "== container access to $d (stat only, port is not opened)"
  BUILDER_DOCKER_OPTS="--device $d --group-add $(stat -c %g "$d")" in_builder "ls -l $d; id; test -r $d -a -w $d && echo rw-ok || echo no-access"
done
echo "== qemu-xtensa trial install (throwaway container, nothing is kept)"
in_builder 'python3 "$IDF_PATH/tools/idf_tools.py" install qemu-xtensa >/tmp/inst.log 2>&1; tail -3 /tmp/inst.log
q=$(ls -d "$IDF_TOOLS_PATH"/tools/qemu-xtensa/*/qemu/bin/qemu-system-xtensa 2>/dev/null | head -1)
echo "binary: ${q:-not installed}"
[[ -n "$q" ]] && { ldd "$q" | grep "not found" || echo "all libs found"; "$q" --version 2>&1 | head -1; }'

echo "== qemu-xtensa: missing libs (manual extract, throwaway container)"
in_builder 'python3 "$IDF_PATH/tools/idf_tools.py" download qemu-xtensa >/dev/null 2>&1
t=$(ls "$IDF_TOOLS_PATH"/dist/qemu-xtensa-*.tar.xz | head -1); mkdir -p /tmp/q && tar -xJf "$t" -C /tmp/q
ldd /tmp/q/qemu/bin/qemu-system-xtensa | grep "not found" || echo "all libs found"'
echo "== qemu-xtensa with apt libs (throwaway root container, nothing is kept)"
docker run --rm --entrypoint bash "$BUILDER_IMAGE" -lc '
apt-get update -qq >/dev/null 2>&1 && apt-get install -y -qq libsdl2-2.0-0 libslirp0 >/dev/null 2>&1 && echo "apt: installed libsdl2-2.0-0 libslirp0"
export IDF_PATH=/opt/esp-idf IDF_TOOLS_PATH=/opt/espressif
python3 "$IDF_PATH/tools/idf_tools.py" install qemu-xtensa 2>&1 | tail -1
q=$(ls -d "$IDF_TOOLS_PATH"/tools/qemu-xtensa/*/qemu/bin/qemu-system-xtensa 2>/dev/null | head -1)
echo "binary: ${q:-not installed}"; [[ -n "$q" ]] && "$q" --version | head -1
echo "== gtest via apt (candidate)"; apt-cache policy libgtest-dev | sed -n 1,3p'
echo "== entrypoint"
docker run --rm --entrypoint cat "$BUILDER_IMAGE" /usr/local/bin/entrypoint.sh
