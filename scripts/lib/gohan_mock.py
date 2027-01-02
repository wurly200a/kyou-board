# go-han の模擬サーバ(REQ-010。phase11b)。架空の 4 人・3 日分の予定を、/api/meals と同じ形で返す(形は docs/architecture/06-time-network.md)。
# QEMU のファームウェアは 10.0.2.2:8080(QEMU から見たコンテナ)につなぐ。外には出ない。読み取りだけ
# 同じポートで、気象庁の天気予報の JSON のまねも返す(REQ-017。phase14)。東京地方の架空の予報で、17 時の発表。大きさは実物の大きいほう(約 7 KB。実物は最大 6,360 バイト)に合わせる
#   python3 -I scripts/lib/gohan_mock.py [ポート] [状態のファイル] [天気の発表の日(2026-12-16)。既定は今日]
# 状態のファイルの中身で答えを変える(要求のたびに読む。ファイルがなければ plan)。sim-test が使う:
#   plan = ふだんの予定 / change = 明日の夕が 1 人変わった予定 / denied = 401 / down = 503
# 天気は <状態のファイル>-weather: plan = ふだんの予報 / old = 1 日前の発表 / broken = 形の違う JSON / down = 503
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
fixed_day = datetime.date.fromisoformat(sys.argv[3]) if len(sys.argv) > 3 else None


def state(suffix: str = "") -> str:
    try:
        return pathlib.Path(f"{state_file}{suffix}").read_text().strip() if state_file else "plan"
    except OSError:
        return "plan"


def weather(today: datetime.date) -> list:
    def times(*at):  # (何日後, 時)
        return [f"{today + datetime.timedelta(d)}T{h:02}:00:00+09:00" for d, h in at]

    def area(name, code, **values):
        return {"area": {"name": name, "code": code}, **values}

    long = "北の風　後　北東の風　やや強く　海上　では　北東の風　強く"
    places = [("東京地方", "130010"), ("伊豆諸島北部", "130020"), ("伊豆諸島南部", "130030"), ("小笠原諸島", "130040")]
    points = [("東京", "44132"), ("大島", "44172"), ("八丈島", "44263"), ("父島", "44301")]
    sky = ["晴れ　時々　くもり", "くもり　昼過ぎ　から　雨　所により　夕方　から　雷　を伴う", "雨　後　晴れ"]
    week = [(d, 0) for d in range(1, 8)]
    report = {"publishingOffice": "気象庁", "reportDatetime": times((0, 17))[0]}
    return [report | {"timeSeries": [
        {"timeDefines": times((0, 17), (1, 0), (2, 0)),
         "areas": [area(n, c, weatherCodes=["101", "212", "311"], weathers=sky, winds=[long] * 3, waves=["１．５メートル　後　２．５メートル"] * 3) for n, c in places]},
        {"timeDefines": times((0, 18), (1, 0), (1, 6), (1, 12), (1, 18)), "areas": [area(n, c, pops=["10", "0", "20", "60", "50"]) for n, c in places]},
        {"timeDefines": times((1, 0), (1, 9)), "areas": [area(n, c, temps=["3", "12"]) for n, c in points]}]},
        report | {"timeSeries": [
            {"timeDefines": times(*week), "areas": [area(n, c, weatherCodes=["201"] * 7, pops=["30"] * 7, reliabilities=["A"] * 7) for n, c in places]},
            {"timeDefines": times(*week), "areas": [area(n, c, **{k: ["10"] * 7 for k in ("tempsMin", "tempsMinUpper", "tempsMinLower", "tempsMax", "tempsMaxUpper", "tempsMaxLower")})
                                                    for n, c in points]}],
            "tempAverage": {"areas": [area(n, c, min="1.5", max="10.2") for n, c in points]},
            "precipAverage": {"areas": [area(n, c, min="0.0", max="9.0") for n, c in points]}}]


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
        if url.path == "/bosai/forecast/data/forecast/130000.json":
            now = state("-weather")
            if now == "down":
                return self.reply(503)
            day = (fixed_day or datetime.date.today()) - datetime.timedelta(1 if now == "old" else 0)
            return self.reply(200, json.dumps({"error": "changed"} if now == "broken" else weather(day), ensure_ascii=False).encode())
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
