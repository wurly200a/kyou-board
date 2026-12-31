# 名前(mDNS)で開けるかを、QEMU の中の試しのアプリ(probe-settings-fw の level 2)に聞く。 mdns.py <作業ディレクトリ>
# QEMU の hostfwd を通すと送り元が 127.0.0.1 になり、mDNS の部品が別のネットワークとみなして捨てる。そこで、仮想の LAN に
# もう 1 台の端末(10.0.2.77)の役でつなぎ、スマートフォンと同じマルチキャスト(224.0.0.251:5353)で聞く
import shutil, socket, struct, subprocess, sys, time
b = sys.argv[1]
img, mine, qemu = f"{b}/mdns.bin", 8153, 8154
shutil.copy(f"{b}/l2/flash.bin", img)
lan = socket.socket(socket.AF_INET, socket.SOCK_DGRAM); lan.bind(("127.0.0.1", mine)); lan.settimeout(0.2)
log = open(f"{b}/mdns.log", "wb")
q = subprocess.Popen(["qemu-system-xtensa", "-machine", "esp32", "-display", "none", "-serial", "mon:stdio",
    "-netdev", "user,id=u", "-netdev", f"socket,id=s,udp=127.0.0.1:{mine},localaddr=127.0.0.1:{qemu}",
    "-netdev", "hubport,id=h1,hubid=0,netdev=u", "-netdev", "hubport,id=h2,hubid=0,netdev=s",
    "-nic", "hubport,hubid=0,model=open_eth", "-drive", f"file={img},if=mtd,format=raw"],
    stdin=subprocess.DEVNULL, stdout=log, stderr=subprocess.STDOUT)
SRC, DST = bytes([10, 0, 2, 77]), bytes([224, 0, 0, 251])
def name(s): return b"".join(bytes([len(p)]) + p.encode() for p in s.split(".")) + b"\0"
def send(dns):
    udp = struct.pack(">4H", 5353, 5353, 8 + len(dns), 0) + dns  # 検査の和は 0(なし)
    ip = struct.pack(">BBHHHBBH", 0x45, 0, 20 + len(udp), 0, 0, 255, 17, 0) + SRC + DST
    c = sum(struct.unpack(">10H", ip)); c = (c & 0xffff) + (c >> 16); c = ~(c + (c >> 16)) & 0xffff
    lan.sendto(b"\x01\0\x5e\0\0\xfb" + b"\x02\0\0\0\0\x77" + b"\x08\0" + ip[:10] + struct.pack(">H", c) + ip[12:] + udp, ("127.0.0.1", qemu))
def answers(seconds):  # 本体からの答え・名乗り(最初の名前とアドレス)
    out, end = [], time.time() + seconds
    while time.time() < end:
        try: f = lan.recv(2000)
        except OSError: continue
        if f[12:14] != b"\x08\0" or f[23] != 17 or f[26:30] != bytes([10, 0, 2, 15]) or f[36:38] != struct.pack(">H", 5353): continue
        d = f[42:]
        if not d[2] & 0x80: continue
        i, parts = 12, []
        while d[i]: parts.append(d[i + 1:i + 1 + d[i]].decode()); i += 1 + d[i]
        out.append((".".join(parts), ".".join(map(str, d[-4:]))))
    return out
def ask(n, seconds=2):
    answers(0.3); send(struct.pack(">6H", 0, 0, 1, 0, 0, 0) + name(n) + struct.pack(">2H", 1, 1)); return answers(seconds)
try:
    end = time.time() + 30
    while time.time() < end and b"probe: ready" not in open(f"{b}/mdns.log", "rb").read(): time.sleep(0.2)
    print("announced:", sorted(set(answers(6))))
    print("ask kyou-board.local:", ask("kyou-board.local"))
    print("ask other-name.local:", ask("other-name.local"))
    # 同じ名前の 2 台目(10.0.2.77)が名乗る
    send(struct.pack(">6H", 0, 0x8400, 0, 1, 0, 0) + name("kyou-board.local") + struct.pack(">2HIH", 1, 0x8001, 120, 4) + SRC)
    print("after a second kyou-board.local:", sorted(set(answers(6))))
    print("ask kyou-board.local:", ask("kyou-board.local"))
    print("ask kyou-board-2.local:", ask("kyou-board-2.local"))
finally:
    q.kill()
