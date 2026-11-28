#!/usr/bin/env bash
# desc: phase01b Step 0: USB シリアルとコンテナからの読み取り(書き込みはしない)
set -uo pipefail
source "$REPO_ROOT/scripts/lib/builder.sh"
PORT="${ESPPORT:-/dev/ttyUSB0}"
mkdir -p "$CAPTURE_DIR"

echo "=== host: device"
ls -l "$PORT" /dev/serial/by-id/ 2>&1
real="$(readlink -f "$PORT")"
gid="$(stat -c %g "$real")"
echo "port=$PORT real=$real group_gid=$gid user_groups=$(id -G)"
fuser "$real" 2>&1 && echo "WARN: port in use" || echo "port not in use"

OPTS="--device $real:$real --group-add $gid"
echo "=== container: tools"
BUILDER_DOCKER_OPTS="$OPTS" in_builder 'esptool.py version | tail -1; python -c "import serial; print(\"pyserial\", serial.VERSION)"; python -m serial.tools.miniterm --help >/dev/null 2>&1 && echo "miniterm ok"; id; ls -l '"$real"
echo "=== container: chip_id (read only)"
BUILDER_DOCKER_OPTS="$OPTS" in_builder "esptool.py --port $real chip_id"; rc1=$?
echo "=== container: flash_id (read only)"
BUILDER_DOCKER_OPTS="$OPTS" in_builder "esptool.py --port $real flash_id"; rc2=$?
echo "=== container without --group-add (expect permission error)"
BUILDER_DOCKER_OPTS="--device $real:$real" in_builder "esptool.py --port $real chip_id 2>&1 | tail -3"
echo "=== result: chip_id rc=$rc1 flash_id rc=$rc2"
[[ $rc1 -eq 0 && $rc2 -eq 0 ]]
