#!/usr/bin/env bash
# desc: phase01b Step 0: TTY なしでシリアルを読む試し(リセットして数秒読むだけ。書き込みはしない)
set -uo pipefail
source "$REPO_ROOT/scripts/lib/builder.sh"
PORT="$(readlink -f "${ESPPORT:-/dev/ttyUSB0}")"
SECS="${1:-5}"
BUILDER_DOCKER_OPTS="--device $PORT:$PORT --group-add $(stat -c %g "$PORT")" in_builder "python - <<'PY'
import serial, time, sys
s = serial.Serial('$PORT', 115200, timeout=0.2)
# EN をパルスしてリセット(esptool の hard reset と同じ: RTS=EN, DTR=IO0)
s.dtr = False; s.rts = True; time.sleep(0.1); s.rts = False
end = time.time() + $SECS
while time.time() < end:
    b = s.read(4096)
    if b:
        sys.stdout.write(b.decode('utf-8', 'replace')); sys.stdout.flush()
PY"
