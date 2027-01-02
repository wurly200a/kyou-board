# 設定画面(REQ-008、REQ-014)と、家のネットワークでの名前(REQ-014)、切れたときの情報の画面(phase12b)を QEMU で確かめる。sim-test が、ほかの確認と並べて、コンテナの中で動かす。
#   python3 -I scripts/lib/sim_home.py <QEMU のコマンド> <その中のフラッシュイメージ> <出荷時のイメージの写し> <ログの置き場所>
# 出荷時の状態から始める。ログインなしでは読み書きできない → 並びを保存して再起動 → ログインしたまま(REQ-025) → 新しい並びと、ゴミの日が未設定の画面 → 名前と情報の画面 → ゴミの日の表と時刻を保存して再起動(REQ-015) → すべて消す、を通す。
# 仮想の LAN に別の端末(10.0.2.77)の役でつなぎ、マルチキャストで名前を聞く。QEMU の hostfwd では送り元が 127.0.0.1 になり、
# mDNS の部品が別のネットワークとみなして答えない(docs/results/phase12b.md)
import hashlib, http.client, json, os, re, socket, struct, subprocess, sys, time

run, original, img, out = sys.argv[1:5]
LAN, QEMU, PORT, NAME = 8153, 8154, 8082, "kyou-7f3a.local"
DEVICE_PASSWORD = "k7m2x9pf3w"  # QEMU だけの、決まった値(setup_mode.cpp)
ME, BOARD = bytes([10, 0, 2, 77]), bytes([10, 0, 2, 15])
monitor, log_path = f"{out}/home-mon.sock", f"{out}/home-qemu.log"
log = open(log_path, "wb")
lan = socket.socket(socket.AF_INET, socket.SOCK_DGRAM); lan.bind(("127.0.0.1", LAN)); lan.settimeout(0.2)
nic = "-nic user,model=open_eth"
if nic not in run: raise SystemExit("sim-home: FAIL (the QEMU command has changed)")
net = (f"-netdev user,id=u,hostfwd=tcp:127.0.0.1:{PORT}-:80 -netdev socket,id=s,udp=127.0.0.1:{LAN},localaddr=127.0.0.1:{QEMU} "
       "-netdev hubport,id=h1,hubid=0,netdev=u -netdev hubport,id=h2,hubid=0,netdev=s -nic hubport,id=board,hubid=0,model=open_eth")
command = run.replace(original, img).replace(nic, net)
def boot():  # 再起動のところで QEMU を終わらせる(-no-reboot。理由は sim_setup.py と同じ)
    return subprocess.Popen(["bash", "-c", f"exec env {command} -no-reboot -monitor unix:{monitor},server,nowait"], stdin=subprocess.PIPE, stdout=log, stderr=subprocess.STDOUT)
q = boot()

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

def restarted():
    global q
    try: q.wait(20)
    except subprocess.TimeoutExpired: fail("not restarted")

def ask(method, path, body=None, cookie=None, raw=None, host=f"127.0.0.1:{PORT}", **headers):
    c = http.client.HTTPConnection("127.0.0.1", PORT, timeout=15)
    headers = {k.replace("_", "-"): v for k, v in headers.items()} | {"Host": host}
    if cookie: headers["Cookie"] = f"sid={cookie}"
    if body is not None or raw is not None:
        headers.setdefault("Content-Type", "application/json")
        body = raw or json.dumps(body, ensure_ascii=False).encode()
    c.request(method, path, body, headers)
    r = c.getresponse(); d = r.read().decode(); c.close()
    return r.status, d, r.getheader("Set-Cookie") or ""

def expect(what, got, want):
    if got != want: fail(f"{what}: {got!r}, expected {want!r}")

tokens = []
COOKIE = r"sid=([0-9a-f]{32}); Max-Age=34560000; HttpOnly; SameSite=Strict; Path=/"
def login():
    status, _, cookie = ask("POST", "/api/login", {"password": "K7m2x 9pf3w"}, host=NAME, Origin=f"http://{NAME}")
    m = re.fullmatch(COOKIE, cookie)
    if status != 200 or not m: fail(f"login {status} {cookie!r}")
    tokens.append(m[1])
    return m[1]

def features(*on): return {"features": [{"id": i, "on": o} for i, o in on]}

# 何も設定していないときの並びと、ログインなしで断ること
wait_for("kyou-board features: v1 meals=on garbage=on")
wait_for("kyou-board web: settings page ready")
wait_for("kyou-board net: got ip 10.0.2.15")
wait_for("kyou-board rules: no table saved")
wait_for("kyou-board time: synced")  # 下で、再起動のあとの 2 回目を数えるため
chosen = features(("garbage", True), ("meals", False))
status, page, _ = ask("GET", "/")
if status != 200 or "本体の − か + を押して" not in page: fail(f"page {status}")
if "ゴミの日の設定" not in ask("GET", "/garbage")[1]: fail("no garbage page")
for method, path, body in (("GET", "/api/settings", None), ("POST", "/api/settings", chosen), ("POST", "/api/erase", {}),
                           ("GET", "/api/garbage", None), ("POST", "/api/garbage", {}), ("POST", "/api/garbage/check", {}),
                           ("GET", "/api/export", None), ("POST", "/api/import", {}), ("POST", "/api/logout-others", {})):
    expect(f"{method} {path} without login", ask(method, path, body)[:2], (401, '{"error":"login"}'))
    expect(f"{method} {path} with a made-up session", ask(method, path, body, cookie="0" * 32)[0], 401)
expect("wrong password", ask("POST", "/api/login", {"password": "k7m2x9pf3x"}), (401, '{"error":"password"}', ""))
expect("login from another site", ask("POST", "/api/login", {"password": DEVICE_PASSWORD}, Origin="http://other.example")[0], 403)
expect("login by a form", ask("POST", "/api/login", {"password": DEVICE_PASSWORD}, Content_Type="text/plain")[0], 415)
# ログインすると読み書きできる
sid = login()
expect("settings", json.loads(ask("GET", "/api/settings", cookie=sid)[1]), features(("meals", True), ("garbage", True)) | {"wifi": "example-home", "others": 0})
expect("saving from another site", ask("POST", "/api/settings", chosen, cookie=sid, Origin="http://other.example")[0], 403)
expect("erasing from another site", ask("POST", "/api/erase", {}, cookie=sid, Origin="http://other.example")[0], 403)
expect("everything off", ask("POST", "/api/settings", features(("garbage", False), ("meals", False)), cookie=sid)[:2], (400, '{"error":"all-off"}'))
expect("missing feature", ask("POST", "/api/settings", features(("garbage", True)), cookie=sid)[:2], (400, '{"error":"mismatch"}'))
expect("not settings", ask("POST", "/api/settings", {}, cookie=sid)[:2], (400, '{"error":"json"}'))
expect("save", ask("POST", "/api/settings", chosen, cookie=sid, Origin=f"http://127.0.0.1:{PORT}")[:2], (200, '{"ok":true}'))
restarted()
before = len(text())
q = boot()

# 食事の予定は、画面にも出さず、取りにも行かない。ゴミ出しがふだんの画面になる
wait_for("kyou-board features: v1 garbage=on meals=off")
wait_for("kyou-board net: got ip 10.0.2.15", 2)
wait_for("kyou-board time: synced", 2)
screen_is("unset")
if "kyou-board led: blink" in text(): fail("a notice without a table")
# 再起動のあともログインしたまま。ページを開くたびに、印の期限を渡し直す(REQ-025)
status, _, cookie = ask("GET", "/api/settings", cookie=sid)
if status != 200 or (m := re.fullmatch(COOKIE, cookie)) is None or m[1] != sid: fail(f"the login did not last over a restart: {status}")
if "kyou-board gohan:" in text()[before:]: fail("go-han ran although it is off")
wait_for(f"kyou-board net: name {NAME} ready", 2)
for _ in range(5):  # 名乗り終わる(約 1 秒)まで、答えないことがある
    found = look_up(NAME)
    if found: break
if found != "10.0.2.15": fail(f"{NAME} -> {found}")
if (other := look_up("kyou-0000.local")) is not None: fail(f"answered for another name: {other}")
send("btn minus press"); send("btn minus release")
wait_for("kyou-board page: 2/2")
# スマートフォンで読む QR コード(REQ-025)。Enter で文字に切り替わる
screen_is("info-qr")
send("btn enter press"); send("btn enter release")
wait_for("kyou-board info: text")
screen_is("info")

# ほかの端末をすべてログアウトする(REQ-025)
lost, sid = sid, login()
expect("other devices", json.loads(ask("GET", "/api/settings", cookie=sid)[1])["others"], 1)
expect("logging out from another site", ask("POST", "/api/logout-others", {}, cookie=sid, Origin="http://other.example")[0], 403)
expect("logging out the others", ask("POST", "/api/logout-others", {}, cookie=sid)[:2], (200, '{"ok":true}'))
expect("the lost device", ask("GET", "/api/settings", cookie=lost)[0], 401)
expect("other devices after that", json.loads(ask("GET", "/api/settings", cookie=sid)[1])["others"], 0)

# 続けて間違えると、正しくても受け付けない。ログインしている端末には影響しない
for n in range(5): status = ask("POST", "/api/login", {"password": "x"})[0]
expect("fifth wrong password", status, 429)
expect("right password while locked", ask("POST", "/api/login", {"password": DEVICE_PASSWORD})[:2], (429, '{"error":"locked"}'))
expect("settings while locked", json.loads(ask("GET", "/api/settings", cookie=sid)[1])["features"], chosen["features"])

# ゴミの日の表と知らせる時刻(REQ-015)。架空の地域で、上限いっぱいの大きさの表 2 つを、検査して、保存して、再起動のあとに使う。
# 品目 P は日付で入れるもので、もう来ない。次の収集を先まで探すので、画面のループの計算がいちばん多い
def table(year, weekday):
    t = f"period {year}-04-01 {year + 1}-03-31\n" + "".join(f"item {c} {n}\n" for c, n in (
        ("K", "可燃 icon=fire"), ("S", "びん・缶 short=資源 icon=bottle"), ("F", "不燃 icon=bulb"), ("E", "枝木 icon=branch"), ("P", "古紙")))
    t += f"K weekly tue fri\nS weekly {weekday}\nE every 2 weeks from 2026-12-17\nF every 2 weeks from 2026-12-24\n"
    if year == 2026: t += "add 2026-04-05 P\n"
    days = [f"{year}-{m:02}-{d:02}" for m in range(5, 12) for d in range(1, 31)] + [f"{year}-12-{d:02}" for d in range(1, 11)]
    for d in days:
        line = f"skip {d} F\n"
        if len((t + line).encode()) > 3900: break
        t += line
    return t + "#" * (3900 - len(t.encode()))
this_year, next_year = table(2026, "thu"), table(2027, "mon")
hours = {"evening": {"on": True, "from": "19:30"}, "morning": {"on": False, "from": "05:30", "until": "08:00"}}
expect("garbage settings before saving", json.loads(ask("GET", "/api/garbage", cookie=sid)[1]) | {"hours": 0}, {"today": "2026-12-16", "table": "", "next": "", "hours": 0})
status, checked, _ = ask("POST", "/api/garbage/check", {"table": this_year}, cookie=sid)
if status != 200: fail(f"check {status} {checked}")
checked = json.loads(checked)
expect("check", (checked["errors"], checked["warnings"]), ([], []))
if ["2026-12-17", 10, False] not in checked["days"]: fail(f"the list of days: {checked['days'][-30:]}")
# 毎日 12 品目の、いちばん長い一覧(500 日)
longest = "period 2026-04-01 2027-08-13\n" + "".join(f"item {c} 髙\n{c} weekly sun mon tue wed thu fri sat\n" for c in "ABCDEFGHIJKL")
checked = json.loads(ask("POST", "/api/garbage/check", {"table": longest}, cookie=sid)[1])
expect("the longest list", (len(checked["days"]), checked["warnings"][0], len(checked["warnings"])), (500, {"kind": "no-glyph", "item": "A"}, 12))
expect("check of a wrong line", [e["line"] for e in json.loads(ask("POST", "/api/garbage/check", {"table": "item A x\nA weekly fry"}, cookie=sid)[1])["errors"]], [2])
expect("tables from another site", ask("POST", "/api/garbage", {"table": this_year, "next": ""}, cookie=sid, Origin="http://other.example")[0], 403)
# 本体のメモリやスタックを使い切る形のもの。あとの確認が、再起動していないことも確かめる
expect("nothing but errors", len(json.loads(ask("POST", "/api/garbage/check", {"table": "x\n" * 1900}, cookie=sid)[1])["errors"]), 20)
expect("deep JSON without login", ask("POST", "/api/login", raw=b"[" * 1000)[:2], (400, '{"error":"json"}'))
expect("deep JSON", ask("POST", "/api/garbage/check", cookie=sid, raw=b"[" * 9000)[:2], (400, '{"error":"json"}'))
expect("a broken table", ask("POST", "/api/garbage", {"table": "x", "next": ""}, cookie=sid)[:2], (400, '{"error":"table"}'))
expect("too large", ask("POST", "/api/garbage", {"table": "#" * 11000, "next": ""}, cookie=sid)[0], 413)
expect("saving the tables", ask("POST", "/api/garbage", {"table": this_year, "next": next_year, "hours": hours}, cookie=sid)[:2], (200, '{"ok":true}'))
restarted()
q = boot()
wait_for("kyou-board rules: saved table")
wait_for("kyou-board rules: next table saved")
wait_for("kyou-board reminder: hours evening=19:30 morning=05:30-08:00 morning-off")
wait_for("kyou-board net: got ip 10.0.2.15", 3)
wait_for("kyou-board led: blink")
screen_is("notify-evening")
expect("the lost device after a restart", ask("GET", "/api/garbage", cookie=lost)[0], 401)
expect("garbage settings", json.loads(ask("GET", "/api/garbage", cookie=sid)[1]), {"today": "2026-12-16", "table": this_year, "next": next_year, "hours": hours})
# 書き出し(REQ-018)。人に渡せるように、設定だけが入る。下で、すべて消したあとに読み込む
exported = ask("GET", "/api/export", cookie=sid)[1]
expect("the exported file", json.loads(exported), {"kind": "kyou-board-settings", "version": 1, "table": this_year, "next": next_year, "hours": hours} | chosen)
for value in (DEVICE_PASSWORD, "example-home", sid):
    if value in exported: fail("the exported file has the password, the session or the Wi-Fi name")

# すべて消す: どちらの保存場所も、中身が残らない(partitions.csv の nvs と wifi_cfg)
def saved():
    with open(img, "rb") as f: data = f.read()
    return data[0x9000:0xf000] + data[0x210000:0x214000]
if b"garbage=on meals=off" not in saved() or DEVICE_PASSWORD.encode() not in saved(): fail("the settings are not where they should be")
if b"v1 " + hashlib.sha256(sid.encode()).hexdigest()[:32].encode() not in saved(): fail("the login is not saved")
if any(t.encode() in saved() for t in tokens): fail("a session itself is saved")
expect("erase", ask("POST", "/api/erase", {}, cookie=sid)[:2], (200, '{"ok":true}'))
wait_for("kyou-board storage: everything erased")
restarted()
if saved().strip(b"\xff"): fail("something is left after erasing everything")
q = boot()
wait_for("kyou-board features: v1 meals=on garbage=on", 2)
wait_for("kyou-board rules: no table saved", 3)

# 読み込みの誤りを断り、消す前のファイルを読み込むと、同じ設定に戻る
wait_for("kyou-board web: settings page ready", 4)
wait_for("kyou-board net: got ip 10.0.2.15", 4)
expect("the login after erasing everything", ask("GET", "/api/settings", cookie=sid)[0], 401)
sid = login()
expect("import from another site", ask("POST", "/api/import", raw=exported.encode(), cookie=sid, Origin="http://other.example")[0], 403)
expect("another file", ask("POST", "/api/import", {"features": []}, cookie=sid)[:2], (400, '{"error":"file"}'))
expect("a newer file", ask("POST", "/api/import", json.loads(exported) | {"version": 2}, cookie=sid)[:2], (400, '{"error":"version"}'))
expect("import", ask("POST", "/api/import", raw=exported.encode(), cookie=sid)[:2], (200, '{"ok":true}'))
restarted()
q = boot()
wait_for("kyou-board features: v1 garbage=on meals=off", 3)
wait_for("kyou-board net: got ip 10.0.2.15", 5)
wait_for("kyou-board led: blink", 2)
expect("export after the import", ask("GET", "/api/export", cookie=sid)[1], exported)

# QEMU の open_eth のドライバは、切れて戻ると受信の位置がずれ、しばらくすると受け取れなくなる(実機の Wi-Fi では使わない)。
# そのため、切る確認はいちばん最後に行い、戻ったあとの通信は少しだけにする
wait_for(f"kyou-board net: name {NAME} ready", 5)
send("btn minus press"); send("btn minus release")
wait_for("kyou-board page: 2/2", 2)
screen_is("info-qr")
# 切れると、画面でそれが分かる。戻ると、また名前で見つかる
ask_monitor("set_link open_eth.0 off")
wait_for("kyou-board net: lost ip")
screen_is("info-offline")
ask_monitor("set_link open_eth.0 on")
wait_for("kyou-board net: got ip 10.0.2.15", 6)
screen_is("info-qr")
for _ in range(5):
    found = look_up(NAME)
    if found: break
if found != "10.0.2.15": fail(f"{NAME} after reconnecting -> {found}")
q.kill(); q.wait()
for value in (DEVICE_PASSWORD, "example-home", *tokens):
    if value in text(): fail("the log shows the password, a session or the Wi-Fi name")
web = min(int(n) for n in re.findall(r"kyou-board web: .*\(stack free (\d+)\)", text()))
if web < 2048: fail(f"web stack below the floor (2048): {web}")
print(f"sim-home: PASS (nothing without login; a login lasted over restarts, other devices were logged out; the saved order was used after a restart, with no fetching for a feature that is off; two full-size garbage tables were checked, saved and used after a restart; found by name; the information screen followed the connection; five wrong passwords locked; erasing left nothing; importing the exported file brought the same settings back; nothing secret in the log; web stack free {web})")
