# 初期設定のページを QEMU で確かめる(REQ-012。phase12a)。sim-test が、ほかの確認と並べて、コンテナの中で動かす。
#   python3 -I scripts/lib/sim_setup.py <QEMU のコマンド> <その中のフラッシュイメージ> <代わりに使う写し> <ログの置き場所>
# 案内の画面とページを出し、入力の誤りを断る → 保存して再起動 → つながらない → 失敗を画面とページに出す → 保存し直して再起動 →
# つながって確認済みになる、までを通す。画面はスナップショットと照合し、名前とパスワードがログに出ないことを見る
import http.client, json, os, re, socket, subprocess, sys, time

run, original, img, out = sys.argv[1:5]
PORT, DNS_PORT, SSID, PASSWORD = 8081, 8053, "例の Wi-Fi", "mock pass-1234"
DEVICE_PASSWORD = "k7m2x9pf3w"  # QEMU だけの、決まった値(setup_mode.cpp)
monitor = f"{out}/setup-mon.sock"
log_path = f"{out}/setup-qemu.log"
log = open(log_path, "wb")

# QEMU は、ファームウェアが再起動すると割り込みの初期化で落ちることがある(phase11c と同じ場所。実機では起きなかった)。
# -no-reboot で再起動のところで終わらせ、同じイメージで起動し直す
def boot():
    command = run.replace(original, img).replace("model=open_eth", f"model=open_eth,hostfwd=tcp:127.0.0.1:{PORT}-:80,hostfwd=udp:127.0.0.1:{DNS_PORT}-:53")
    return subprocess.Popen(["bash", "-c", f"exec env {command} -no-reboot -monitor unix:{monitor},server,nowait"], stdin=subprocess.PIPE, stdout=log, stderr=subprocess.STDOUT)
q = boot()

def fail(why):
    q.kill()
    print(f"sim-setup: FAIL ({why})")
    raise SystemExit(1)

def text(): return open(log_path, "rb").read().decode(errors="replace")

def wait_for(s, count=1):
    for _ in range(80):
        if text().count(s) >= count: return
        if q.poll() is not None: fail(f"qemu stopped before '{s}'")
        time.sleep(0.5)
    fail(f"no '{s}' x{count}")

def send(s): q.stdin.write(s.encode() + b"\n"); q.stdin.flush()

def screen_is(name):
    ppm = f"{out}/setup-{name}.ppm"
    for _ in range(5):
        if os.path.exists(ppm): os.remove(ppm)
        with socket.socket(socket.AF_UNIX) as m:
            m.connect(monitor); m.sendall(f"screendump {ppm}\n".encode())
            for _ in range(20):
                if os.path.exists(ppm) and os.path.getsize(ppm): break
                time.sleep(0.1)
        time.sleep(0.2)
        if subprocess.run(["python3", "-I", "scripts/lib/screen_compare.py", ppm, f"docs/images/screens/{name}.png", f"{out}/setup-{name}.png"],
                          stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL).returncode == 0: return
        time.sleep(0.5)
    fail(f"screen differs from {name}.png")

def restarted():
    global q
    try: q.wait(20)
    except subprocess.TimeoutExpired: fail("not restarted")
    q = boot()

def ask(method, path, body=None, **headers):
    c = http.client.HTTPConnection("127.0.0.1", PORT, timeout=15)
    c.request(method, path, body, {k.replace("_", "-"): v for k, v in headers.items()})
    r = c.getresponse(); d = r.read().decode(); c.close()
    return r.status, d

def expect(what, got, want):
    if got != want: fail(f"{what}: {got!r}, expected {want!r}")

def post(ssid, password): return ask("POST", "/api/wifi", json.dumps({"ssid": ssid, "password": password}).encode(), Content_Type="application/json")

wait_for("kyou-board net: got ip")
send("setup start")
wait_for("kyou-board wifi: state unset")
wait_for("kyou-board web: setup page ready")
wait_for("kyou-board setup: screen join")
screen_is("setup-join")
send("setup joined")
wait_for("kyou-board setup: screen open")
screen_is("setup-open")
wait_for("kyou-board dns: ready")
# どの名前にも本体のアドレスを返し、知らない場所への要求はページに送る(スマートフォンで自動で開くように)
query = b"\x12\x34\x01\x00\x00\x01" + bytes(6) + b"\x07example\x04test\x00\x00\x01\x00\x01"
with socket.socket(socket.AF_INET, socket.SOCK_DGRAM) as u:
    u.settimeout(5); u.sendto(query, ("127.0.0.1", DNS_PORT))
    expect("dns", u.recv(512)[-4:], bytes([192, 168, 4, 1]))
c = http.client.HTTPConnection("127.0.0.1", PORT, timeout=15)
c.request("GET", "/generate_204"); r = c.getresponse()
expect("captive portal", (r.status, r.getheader("Location")), (302, "http://192.168.4.1/")); c.close()
status, page = ask("GET", "/")
if status != 200 or "家の Wi-Fi を選んでください" not in page: fail(f"page {status}")
status, state = ask("GET", "/api/wifi")
expect("networks", [(n["ssid"], n["ok"]) for n in json.loads(state)["networks"]], [("example-home", True), ("例のWi-Fi", True), ("guest", False)])
good = json.dumps({"ssid": SSID, "password": PASSWORD}).encode()
expect("form post", ask("POST", "/api/wifi", good, Content_Type="text/plain")[0], 415)
expect("other site", ask("POST", "/api/wifi", good, Content_Type="application/json", Origin="http://other.example")[0], 403)
expect("not json", ask("POST", "/api/wifi", b"x", Content_Type="application/json")[0], 400)
expect("too large", ask("POST", "/api/wifi", b"x" * 1025, Content_Type="application/json")[0], 413)
expect("short password", post(SSID, "short"), (400, '{"error":"password-length"}'))
expect("no name", post("", PASSWORD), (400, '{"error":"ssid-empty"}'))
expect("save", ask("POST", "/api/wifi", good, Content_Type="application/json", Origin=f"http://127.0.0.1:{PORT}"), (200, '{"ok":true}'))
wait_for("kyou-board wifi: saved, restarting")
restarted()

# つながらない Wi-Fi
wait_for("kyou-board net: got ip", 2)
send("setup offline")
wait_for("kyou-board wifi: state trying")
wait_for("kyou-board setup: screen connecting")
screen_is("setup-connecting")
wait_for("kyou-board wifi: not connected, restarting")
restarted()

# 失敗を伝えて、もう一度設定できる
wait_for("kyou-board net: got ip", 3)
send("setup start")
wait_for("kyou-board wifi: state failed")
wait_for("kyou-board setup: screen failed")
screen_is("setup-failed")
wait_for("kyou-board web: setup page ready", 2)
state = ask("GET", "/api/wifi")[1]
expect("failure on the page", json.loads(state)["failed"], {"ssid": SSID, "why": "password"})
if PASSWORD in state: fail("the page returns the password")
send("btn enter press"); send("btn enter release")
wait_for("kyou-board setup: screen join", 2)
screen_is("setup-join")  # 本体のパスワードは、再起動しても同じ
expect("save again", post(SSID, PASSWORD), (200, '{"ok":true}'))
wait_for("kyou-board wifi: saved, restarting", 2)
restarted()

# つながって確認済みになり、ふだんの画面に戻る
wait_for("kyou-board net: got ip", 4)
send("setup start")
wait_for("kyou-board wifi: state trying", 2)
wait_for("kyou-board wifi: confirmed")
send("setup start")
wait_for("kyou-board wifi: state confirmed")
q.kill(); q.wait()
for value in (SSID, PASSWORD, DEVICE_PASSWORD, SSID.encode().hex(), PASSWORD.encode().hex()):
    if value in text(): fail("the log shows the settings")
web, main, dns = (min(int(n) for n in re.findall(rf"{name} stack free (\d+)", text())) for name in ("web", "main", "dns"))
if min(web, main) < 2048 or dns < 1024: fail(f"stack below the floor (web and main 2048, dns 1024): web {web}, main {main}, dns {dns}")
print(f"sim-setup: PASS (bad input refused; join, open, connecting and failed screens matched; a failed network could be set again and was confirmed; nothing in the log; stack free web {web} main {main} dns {dns})")
