#!/usr/bin/env python3
"""シリアルを読み続け、行単位で標準出力に出す(monitor.daemon からコンテナ内で使う)。ADR-0011

  serial_monitor.py <port> [--baud 115200] [--no-reset]

- 起動時に EN をパルスしてリセットする(RTS=EN, DTR=IO0。esptool の hard reset と同じ)。起動ログから取れる
- ANSI のカラーコードと CR を落とす(logs/monitor.log を読みやすくする)
- SIGTERM / SIGINT で終わる
"""
import argparse
import re
import signal
import sys
import time

import serial

ANSI = re.compile(rb"\x1b\[[0-9;]*[A-Za-z]")


def main() -> int:
    ap = argparse.ArgumentParser()
    ap.add_argument("port")
    ap.add_argument("--baud", type=int, default=115200)
    ap.add_argument("--no-reset", action="store_true")
    a = ap.parse_args()

    running = True

    def stop(*_):
        nonlocal running
        running = False

    signal.signal(signal.SIGTERM, stop)
    signal.signal(signal.SIGINT, stop)

    s = serial.Serial(a.port, a.baud, timeout=0.2)
    if a.no_reset:
        s.dtr = False
        s.rts = False
    else:
        s.dtr = False
        s.rts = True
        time.sleep(0.1)
        s.rts = False
    print(f"monitor: {a.port} {a.baud} baud{'' if a.no_reset else ' (reset)'}", flush=True)

    buf = b""
    while running:
        try:
            chunk = s.read(4096)
        except serial.SerialException as e:
            print(f"monitor: serial error: {e}", flush=True)
            return 1
        if not chunk:
            continue
        buf += chunk
        *lines, buf = buf.split(b"\n")
        for line in lines:
            line = ANSI.sub(b"", line).replace(b"\r", b"")
            sys.stdout.write(line.decode("utf-8", "replace") + "\n")
        sys.stdout.flush()
    if buf:
        sys.stdout.write(ANSI.sub(b"", buf).replace(b"\r", b"").decode("utf-8", "replace") + "\n")
    print("monitor: closed", flush=True)
    return 0


if __name__ == "__main__":
    sys.exit(main())
