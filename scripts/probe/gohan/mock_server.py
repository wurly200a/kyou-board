# go-han の模擬サーバ(phase11 Step 0 の試し)。架空の予定を、/api/meals と同じ形で返す
#   python3 -I mock_server.py <ポート> <トークン> [証明書 鍵]
import datetime, json, ssl, sys, urllib.parse
from http.server import BaseHTTPRequestHandler, HTTPServer

TOKEN = sys.argv[2]


class H(BaseHTTPRequestHandler):
    def do_GET(self):
        u = urllib.parse.urlsplit(self.path)
        q = urllib.parse.parse_qs(u.query)
        if u.path != "/api/meals" or self.headers.get("Authorization") != "Bearer " + TOKEN:
            self.send_response(401); self.send_header("Content-Length", "0"); self.end_headers(); return
        d0 = datetime.date.fromisoformat(q["date"][0])
        body = {(d0 + datetime.timedelta(i)).isoformat(): [
            {"user_id": n + 1, "user_name": name, "lunch": (n + i) % 4, "dinner": 0, "defaultLunch": 3, "defaultDinner": 2}
            for n, name in enumerate(["父", "母", "太郎", "花子"])] for i in range(int(q["days"][0]))}
        b = json.dumps(body, ensure_ascii=False).encode()
        self.send_response(200); self.send_header("Content-Type", "application/json; charset=utf-8")
        self.send_header("Content-Length", str(len(b))); self.end_headers(); self.wfile.write(b)

    def log_message(self, *a): pass


s = HTTPServer(("0.0.0.0", int(sys.argv[1])), H)
if len(sys.argv) > 4:
    c = ssl.SSLContext(ssl.PROTOCOL_TLS_SERVER); c.load_cert_chain(sys.argv[3], sys.argv[4])
    s.socket = c.wrap_socket(s.socket, server_side=True)
s.serve_forever()
