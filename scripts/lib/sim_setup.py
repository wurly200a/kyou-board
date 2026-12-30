# 初期設定のページを QEMU で確かめる(REQ-012。phase12a)。sim-test が、ほかの確認と並べて、コンテナの中で動かす。
#   python3 -I scripts/lib/sim_setup.py <QEMU のコマンド> <その中のフラッシュイメージ> <代わりに使う写し> <ログの置き場所>
# UART の "setup web" で Web サーバを始め、入力の誤りを断ること、保存すると再起動し、設定が残ること、値がログに出ないことを見る
import http.client, json, subprocess, sys, time

run, original, img, out = sys.argv[1:5]
PORT, SSID, PASSWORD = 8081, "例の Wi-Fi", "mock pass-1234"
log_path = f"{out}/setup-qemu.log"
log = open(log_path, "wb")

# QEMU は、ファームウェアが再起動すると割り込みの初期化で落ちることがある(phase11c と同じ場所。実機では起きなかった)。
# -no-reboot で再起動のところで終わらせ、同じイメージで起動し直す
def boot():
    command = run.replace(original, img).replace("model=open_eth", f"model=open_eth,hostfwd=tcp:127.0.0.1:{PORT}-:80")
    return subprocess.Popen(["bash", "-c", f"exec env {command} -no-reboot"], stdin=subprocess.PIPE, stdout=log, stderr=subprocess.STDOUT)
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

def ask(method, path, body=None, **headers):
    c = http.client.HTTPConnection("127.0.0.1", PORT, timeout=15)
    c.request(method, path, body, {k.replace("_", "-"): v for k, v in headers.items()})
    r = c.getresponse(); d = r.read().decode(); c.close()
    return r.status, d

def expect(what, got, want):
    if got != want: fail(f"{what}: {got!r}, expected {want!r}")

def post(ssid, password): return ask("POST", "/api/wifi", json.dumps({"ssid": ssid, "password": password}).encode(), Content_Type="application/json")

wait_for("kyou-board net: got ip")
send("setup web")
wait_for("kyou-board wifi: state unset")
wait_for("kyou-board web: setup page ready")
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
try: q.wait(20)
except subprocess.TimeoutExpired: fail("not restarted")
q = boot()
wait_for("kyou-board net: got ip", 2)
send("setup web")
wait_for("kyou-board wifi: state trying")
wait_for("kyou-board web: setup page ready", 2)
if PASSWORD in ask("GET", "/api/wifi")[1]: fail("the page returns the password")
q.kill(); q.wait()
for value in (SSID, PASSWORD, SSID.encode().hex(), PASSWORD.encode().hex()):
    if value in text(): fail("the log shows the settings")
stack = int(text().split("(web stack free ")[1].split(")")[0])
if stack < 2048: fail(f"web stack below the floor (2048): {stack}")
print(f"sim-setup: PASS (bad input refused; the saved network survived a restart; nothing in the log; web stack free {stack})")
