# go-han の模擬サーバ(REQ-010。phase11b)。架空の 4 人・3 日分の予定を、/api/meals と同じ形で返す(形は docs/architecture/06-time-network.md)。
# QEMU のファームウェアは 10.0.2.2:8080(QEMU から見たコンテナ)につなぐ。外には出ない。読み取りだけ
#   python3 -I scripts/lib/gohan_mock.py [ポート] [状態のファイル]
# 状態のファイルの中身で答えを変える(要求のたびに読む。ファイルがなければ plan)。sim-test が使う:
#   plan = ふだんの予定 / change = 明日の夕が 1 人変わった予定 / denied = 401 / down = 503
import datetime
import json
import pathlib
import sys
import urllib.parse
from http.server import BaseHTTPRequestHandler, HTTPServer

TOKEN = "mock-token"
port = int(sys.argv[1]) if len(sys.argv) > 1 else 8080
state_file = pathlib.Path(sys.argv[2]) if len(sys.argv) > 2 else None

# (昼, 夕) × 3 日。1 = なし、2 = 家、3 = 弁当、0 = 既定(昼 3、夕 2)
PEOPLE = [("ちち", [(0, 0), (3, 1), (2, 2)]), ("はは", [(2, 2), (2, 2), (2, 2)]),
          ("たろう", [(0, 0), (0, 0), (1, 1)]), ("ゆき", [(3, 1), (0, 0), (2, 0)])]


def state() -> str:
    try:
        return state_file.read_text().strip() if state_file else "plan"
    except OSError:
        return "plan"


def meals(first: datetime.date, days: int, changed: bool) -> dict:
    out = {}
    for d in range(days):
        rows = []
        for i, (name, plan) in enumerate(PEOPLE):
            lunch, dinner = plan[d % len(plan)]
            if changed and d == 1 and name == "たろう":
                dinner = 1
            rows.append({"user_id": i + 1, "user_name": name, "lunch": lunch, "dinner": dinner, "defaultLunch": 3, "defaultDinner": 2})
        out[(first + datetime.timedelta(d)).isoformat()] = rows
    return out


class Handler(BaseHTTPRequestHandler):
    def reply(self, status: int, body: bytes = b"") -> None:
        self.send_response(status)
        self.send_header("Content-Type", "application/json; charset=utf-8")
        self.send_header("Content-Length", str(len(body)))
        self.end_headers()
        self.wfile.write(body)
        print(f"gohan-mock: {status}", flush=True)

    def do_GET(self) -> None:
        url = urllib.parse.urlsplit(self.path)
        now = state()
        if now == "denied" or self.headers.get("Authorization") != "Bearer " + TOKEN:
            return self.reply(401)
        if now == "down":
            return self.reply(503)
        try:
            query = urllib.parse.parse_qs(url.query)
            first, days = datetime.date.fromisoformat(query["date"][0]), int(query["days"][0])
        except (KeyError, ValueError):
            return self.reply(400)
        if url.path != "/api/meals" or not 1 <= days <= 7:
            return self.reply(404)
        self.reply(200, json.dumps(meals(first, days, now == "change"), ensure_ascii=False).encode())

    def log_message(self, *args) -> None:
        pass


server = HTTPServer(("0.0.0.0", port), Handler)
print("gohan-mock: ready", flush=True)
server.serve_forever()
