# 機能の並びの設定(REQ-008)と、家のネットワークでの名前(REQ-014)、切れたときの情報の画面(phase12b)を QEMU で確かめる。sim-test が、ほかの確認と並べて、コンテナの中で動かす。
#   python3 -I scripts/lib/sim_home.py <QEMU のコマンド> <その中のフラッシュイメージ> <代わりに使う写し> <ログの置き場所>
# 仮想の LAN に別の端末(10.0.2.77)の役でつなぎ、マルチキャストで名前を聞く。QEMU の hostfwd では送り元が 127.0.0.1 になり、
# mDNS の部品が別のネットワークとみなして答えない(docs/results/phase12b.md)
import os, shutil, socket, struct, subprocess, sys, time

run, original, img, out = sys.argv[1:5]
LAN, QEMU, NAME = 8153, 8154, "kyou-7f3a.local"
ME, BOARD = bytes([10, 0, 2, 77]), bytes([10, 0, 2, 15])
shutil.copy(original, img)
# 食事の予定を無効にした設定を、保存してある状態にする(nvs は 0x9000 から 24 KB。partitions.csv)
with open(f"{out}/home-nvs.csv", "w") as f: f.write("key,type,encoding,value\nkyou,namespace,,\nfeatures,data,string,v1 garbage=on meals=off\n")
subprocess.run(["python", "-m", "esp_idf_nvs_partition_gen", "generate", f"{out}/home-nvs.csv", f"{out}/home-nvs.bin", "0x6000"], check=True, stdout=subprocess.DEVNULL)
with open(img, "r+b") as f, open(f"{out}/home-nvs.bin", "rb") as nvs: f.seek(0x9000); f.write(nvs.read())
monitor, log_path = f"{out}/home-mon.sock", f"{out}/home-qemu.log"
log = open(log_path, "wb")
lan = socket.socket(socket.AF_INET, socket.SOCK_DGRAM); lan.bind(("127.0.0.1", LAN)); lan.settimeout(0.2)
nic = "-nic user,model=open_eth"
if nic not in run: raise SystemExit("sim-home: FAIL (the QEMU command has changed)")
net = (f"-netdev user,id=u -netdev socket,id=s,udp=127.0.0.1:{LAN},localaddr=127.0.0.1:{QEMU} "
       "-netdev hubport,id=h1,hubid=0,netdev=u -netdev hubport,id=h2,hubid=0,netdev=s -nic hubport,id=board,hubid=0,model=open_eth")
command = run.replace(original, img).replace(nic, net)
q = subprocess.Popen(["bash", "-c", f"exec env {command} -no-reboot -monitor unix:{monitor},server,nowait"], stdin=subprocess.PIPE, stdout=log, stderr=subprocess.STDOUT)

def fail(why):
    q.kill()
    print(f"sim-home: FAIL ({why})")
    raise SystemExit(1)

def text(): return open(log_path, "rb").read().decode(errors="replace")

def wait_for(s, count=1):
    for _ in range(80):
        if text().count(s) >= count: return
        if q.poll() is not None: fail(f"qemu stopped before '{s}'")
        time.sleep(0.5)
    fail(f"no '{s}' x{count}")

def send(s): q.stdin.write(s.encode() + b"\n"); q.stdin.flush()

def ask_monitor(s):
    with socket.socket(socket.AF_UNIX) as m:
        m.connect(monitor); m.settimeout(1); m.sendall(s.encode() + b"\n")
        got = b""
        try:
            while got.count(b"(qemu)") < 2: got += m.recv(4096)
        except OSError: pass
    return got.decode(errors="replace")

def screen_is(name):
    ppm = f"{out}/home-{name}.ppm"
    for _ in range(8):
        if os.path.exists(ppm): os.remove(ppm)
        ask_monitor(f"screendump {ppm}")
        for _ in range(20):
            if os.path.exists(ppm) and os.path.getsize(ppm): break
            time.sleep(0.1)
        if subprocess.run(["python3", "-I", "scripts/lib/screen_compare.py", ppm, f"docs/images/screens/{name}.png", f"{out}/home-{name}.png"],
                          stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL).returncode == 0: return
        time.sleep(0.5)
    fail(f"screen differs from {name}.png")

def look_up(name):  # 名前を聞いて、返ってきたアドレス。3 秒待っても答えがなければ None
    question = b"".join(bytes([len(p)]) + p.encode() for p in name.split(".")) + b"\0"
    dns = struct.pack(">6H", 0, 0, 1, 0, 0, 0) + question + struct.pack(">2H", 1, 1)
    udp = struct.pack(">4H", 5353, 5353, 8 + len(dns), 0) + dns
    ip = struct.pack(">BBHHHBBH", 0x45, 0, 20 + len(udp), 0, 0, 255, 17, 0) + ME + bytes([224, 0, 0, 251])
    c = sum(struct.unpack(">10H", ip)); c = (c & 0xffff) + (c >> 16); c = ~(c + (c >> 16)) & 0xffff
    frame = b"\x01\0\x5e\0\0\xfb" + b"\x02\0\0\0\0\x77" + b"\x08\0" + ip[:10] + struct.pack(">H", c) + ip[12:] + udp
    lan.sendto(frame, ("127.0.0.1", QEMU))
    end = time.time() + 3
    while time.time() < end:
        try: f = lan.recv(2000)
        except OSError: continue
        if f[12:14] == b"\x08\0" and f[23] == 17 and f[26:30] == BOARD and f[36:38] == b"\x14\xe9" and f[44] & 0x80 and question in f:
            return ".".join(map(str, f[-4:]))
    return None

wait_for("kyou-board net: got ip 10.0.2.15")
wait_for(f"kyou-board net: name {NAME} ready")
for _ in range(5):  # 名乗り終わる(約 1 秒)まで、答えないことがある
    found = look_up(NAME)
    if found: break
if found != "10.0.2.15": fail(f"{NAME} -> {found}")
if (other := look_up("kyou-0000.local")) is not None: fail(f"answered for another name: {other}")
# 食事の予定は、画面にも出さず、取りにも行かない。ゴミ出しがふだんの画面になる
wait_for("kyou-board features: v1 garbage=on meals=off")
wait_for("kyou-board led: blink")
screen_is("notify-evening")
send("btn minus press"); send("btn minus release")
wait_for("kyou-board page: 2/2")
screen_is("info")
# 切れると、画面でそれが分かる。戻ると、また名前で見つかる
ask_monitor("set_link open_eth.0 off")
wait_for("kyou-board net: lost ip")
send("btn enter press"); send("btn enter release")  # 画面が戻るまでの 30 秒を数え直す
screen_is("info-offline")
ask_monitor("set_link open_eth.0 on")
wait_for("kyou-board net: got ip 10.0.2.15", 2)
screen_is("info")
for _ in range(5):
    found = look_up(NAME)
    if found: break
if found != "10.0.2.15": fail(f"{NAME} after reconnecting -> {found}")
q.kill()
if "kyou-board gohan:" in text(): fail("go-han ran although it is off")
print("sim-home: PASS (with the meal plans off only the garbage page was left and nothing was fetched; found by name over multicast, not by another name; the information screen matched, showed the lost connection and came back)")
