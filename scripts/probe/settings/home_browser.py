# 開発機の Chrome(headless)で、QEMU の中の製品の設定画面を操作する(phase12b Step 4)。 home_browser.py <QEMU のポート> <画像の出力先>
# 同じ場所(origin)から確認用のページ(/selftest)を足して出す中継を立て、その中の iframe でログイン → 並べ替え → 全部切る → 保存を行う
import http.client, http.server, re, subprocess, sys, tempfile, threading
board, out = int(sys.argv[1]), sys.argv[2]
TEST = """<!doctype html><meta charset=utf-8><body style=margin:0><iframe id=f src=/ style="border:0;width:100%;height:900px"></iframe><script>
const f = document.getElementById('f'), log = [], sleep = ms => new Promise(r => setTimeout(r, ms));
const $ = s => f.contentDocument.querySelector(s), shown = id => !$('#' + id).hidden, press = s => $(s).click();
const until = async (what, ok) => { for (let i = 0; i < 100; i++) { try { if (ok()) { log.push(what); return; } } catch {} await sleep(100); } throw 'stuck: ' + what; };
const enter = async v => { $('#password').value = v; press('#login button'); };
(async () => { try {
  await until('login page', () => shown('login') && $('#error').hidden);
  await enter('wrong'); await until('wrong key refused', () => $('#error').textContent.includes('違います'));
  await enter('K7M2X 9pf3w'); await until('settings', () => shown('settings') && $('#list').children.length === 2 && $('#error').hidden);
  if (!$('#wifi').textContent.includes('example-home')) throw 'no wifi name';
  const first = () => $('#list li').textContent;
  if (!first().includes('食事の予定') || !first().includes('ふだんの画面')) throw first();
  press('#list li:nth-child(1) button[aria-label$="下へ"]'); await until('reordered', () => first().includes('ゴミ出し') && first().includes('ふだんの画面'));
  press('#list li:nth-child(1) input'); press('#list li:nth-child(2) input'); press('#settings button.main');
  await until('all off refused', () => $('#error').textContent.includes('1 つは'));
  press('#list li:nth-child(1) input');
  press('#ask'); await until('erase asks first', () => shown('erase')); press('#cancel'); await until('cancelled', () => shown('settings'));
  if (location.hash === '#look') return;
  press('#settings button.main'); await until('saved', () => shown('saved'));
  document.title = 'PASS: ' + log.join(', ');
} catch (e) { document.title = 'FAIL: ' + e + ' after ' + log.join(', '); } })();
</script>"""
class Relay(http.server.BaseHTTPRequestHandler):
    def do_GET(self): self.relay()
    def do_POST(self): self.relay()
    def log_message(self, *a): pass
    def relay(self):
        if self.path == "/selftest": status, headers, body = 200, [("Content-Type", "text/html")], TEST.encode()
        else:
            c = http.client.HTTPConnection("127.0.0.1", board, timeout=20)
            sent = self.rfile.read(int(self.headers.get("Content-Length") or 0))
            c.request(self.command, self.path, sent or None, {k: v for k, v in self.headers.items() if k != "Connection"})
            r = c.getresponse(); status, body = r.status, r.read()
            headers = [(k, v) for k, v in r.getheaders() if k in ("Content-Type", "Set-Cookie")]; c.close()
        self.send_response(status)
        for k, v in headers: self.send_header(k, v)
        self.send_header("Content-Length", str(len(body))); self.end_headers(); self.wfile.write(body)
server = http.server.ThreadingHTTPServer(("127.0.0.1", 0), Relay)
threading.Thread(target=server.serve_forever, daemon=True).start()
url = f"http://127.0.0.1:{server.server_port}/selftest"
def chrome(*args):
    with tempfile.TemporaryDirectory(ignore_cleanup_errors=True) as d:
        return subprocess.run(["google-chrome", "--headless=new", f"--user-data-dir={d}", "--no-first-run", "--hide-scrollbars", "--virtual-time-budget=15000", *args],
                              capture_output=True, text=True, timeout=50).stdout
for name, size in (("phone", "500,900"), ("wide", "1000,900")): chrome(f"--window-size={size}", f"--screenshot={out}/home-{name}.png", url + "#look")
m = re.search(r"<title>([^<]*)", chrome("--dump-dom", url)); print("home-browser:", m[1] if m else "FAIL: no result")
sys.exit(0 if m and m[1].startswith("PASS") else 1)
