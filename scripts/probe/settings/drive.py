# probe-settings-fw の実行役(コンテナの中)。QEMU を 6 つ並べて、設定画面・容量・電源断を試す。 drive.py <作業ディレクトリ>
import concurrent.futures, http.client, json, random, shutil, subprocess, sys, time
b = sys.argv[1]

class Board:
    def __init__(self, name, port):
        self.port, self.img, self.log = port, f"{b}/{name}.bin", open(f"{b}/{name}.log", "wb")
        shutil.copy(f"{b}/l1/flash.bin", self.img)
        self.on()
    def on(self):
        self.p = subprocess.Popen(["qemu-system-xtensa", "-machine", "esp32", "-display", "none", "-serial", "mon:stdio",
            "-nic", f"user,model=open_eth,hostfwd=tcp:127.0.0.1:{self.port}-:80", "-drive", f"file={self.img},if=mtd,format=raw"],
            stdin=subprocess.DEVNULL, stdout=self.log, stderr=subprocess.STDOUT)
        t0 = time.time()
        while time.time() - t0 < 40:
            try:
                if self.get("/probe/heap")[0] == 200: return
            except OSError: pass
            except http.client.HTTPException: pass
            time.sleep(0.2)
        raise SystemExit(f"{self.img}: web server did not answer")
    def off(self): self.p.kill(); self.p.wait()
    def ask(self, method, path, body=None, **headers):
        c = http.client.HTTPConnection("127.0.0.1", self.port, timeout=60)
        c.request(method, path, body, {k.replace("_", "-"): v for k, v in headers.items()})
        r = c.getresponse(); d = r.read(); c.close()
        return r.status, d, r.headers
    def get(self, path, **h): return self.ask("GET", path, **h)

def web():
    x = Board("web", 8101); out = [f"heap at start: {x.get('/probe/heap')[1].decode()}"]
    s, d, h = x.get("/"); out.append(f"page: {s}, {len(d)} bytes gzip")
    out.append(f"settings without login: GET {x.get('/api/settings')[0]}, PUT {x.ask('PUT', '/api/settings', '{}')[0]}")
    out.append(f"wrong password: {x.ask('POST', '/login', 'nope')[0]}")
    s, _, h = x.ask("POST", "/login", "probe-pass"); sid = h["Set-Cookie"].split(";")[0]
    value = json.dumps({"v": 1, "features": ["garbage"], "ssid": "例のWi-Fi"}, ensure_ascii=False)
    out.append(f"login {s}; PUT {x.ask('PUT', '/api/settings', value.encode(), Cookie=sid)[0]}; "
               f"PUT from another origin {x.ask('PUT', '/api/settings', '{}', Cookie=sid, Origin='http://evil.example')[0]}")
    s, _, _ = x.get("/", Cookie=sid, X_Pad="p" * 700); out.append(f"700-byte header: {s}")
    for _ in range(50): x.get("/", Cookie=sid)
    out.append(f"heap after 50 pages: {x.get('/probe/heap')[1].decode()}")
    x.off(); x.on()
    out.append(f"after restart: old session {x.get('/api/settings', Cookie=sid)[0]}")
    s, _, h = x.ask("POST", "/login", "probe-pass")
    same = x.get("/api/settings", Cookie=h["Set-Cookie"].split(";")[0])[1].decode() == value
    out.append(f"after restart: settings kept {same}"); x.off(); return out
def capacity():
    x = Board("cap", 8102); out = [x.get("/probe/capacity")[1].decode()]
    x.off(); x.on(); out.append("restart while full: " + x.get("/probe/heap")[1].decode()); x.off(); return out
def cuts(n, count=6):
    x = Board(f"cut{n}", 8110 + n); rnd = random.Random(n); seen = []
    for _ in range(count):
        seen.append(x.get("/probe/cut")[1].decode()); time.sleep(rnd.uniform(0.3, 1.0)); x.off(); x.on()
    seen.append(x.get("/probe/cut")[1].decode()); x.off(); return seen[1:]
with concurrent.futures.ThreadPoolExecutor() as ex:
    w, c, ks = ex.submit(web), ex.submit(capacity), [ex.submit(cuts, i) for i in range(4)]
    print("\n".join(["--- web"] + w.result() + ["--- capacity"] + c.result()))
    r = [s for k in ks for s in k.result()]
    print(f"--- power cut while writing 2000 bytes: {len(r)} cuts, intact {sum(s.startswith('intact') for s in r)}, last {r[-1]}")
    print("\n".join(s for s in r if not s.startswith("intact")))
