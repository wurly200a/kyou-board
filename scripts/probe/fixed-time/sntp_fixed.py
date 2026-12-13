# phase08 Step 0 の調査用: 固定の時刻を返す SNTP サーバ(引数 2 = UNIX 時刻。要求のたびに、最初の要求からの経過秒を足す)
# もとは scripts/lib/sntp_server.py。最小の SNTP サーバ(UDP 123)。要求に、このコンテナの今の時刻を送り返す。
# QEMU のファームウェアは 10.0.2.2(QEMU から見たコンテナ)に問い合わせる(phase07 Step 0 の決めること 6)。
# 一般のユーザーで 123 を開けるため、コンテナに --sysctl net.ipv4.ip_unprivileged_port_start=0 を付ける(scripts/lib/qemu.sh)
import socket, struct, sys, time
NTP_DELTA = 2208988800
s = socket.socket(socket.AF_INET, socket.SOCK_DGRAM)
s.bind(("0.0.0.0", int(sys.argv[1]) if len(sys.argv) > 1 else 123))
FIXED = float(sys.argv[2]) if len(sys.argv) > 2 else None
start = None
print("sntp-server: ready", flush=True)
while True:
    data, addr = s.recvfrom(1024)
    if len(data) < 48:
        continue
    if FIXED is not None:
        start = start or time.monotonic()
        now = FIXED + (time.monotonic() - start) + NTP_DELTA
    else:
        now = time.time() + NTP_DELTA
    sec, frac = int(now), int((now % 1) * 2**32)
    reply = struct.pack("!B B b b 11I", (0 << 6) | (4 << 3) | 4, 1, 0, -20, 0, 0, 0x4C4F434C,
                        sec, frac, *struct.unpack("!II", data[40:48]), sec, frac, sec, frac)
    s.sendto(reply, addr)
    print(f"sntp-server: replied to {addr[0]}", flush=True)
