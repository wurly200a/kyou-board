# go-han の実サーバに読み取りだけでつなぎ、応答の形・大きさ・時間を確かめる(phase11 Step 0)。
#   scripts/run.sh probe-gohan-live から実行する。接続先・トークン・名前・予定は表示しない。応答は captures/ に置く
import collections, datetime, http.client, json, os, ssl, sys, time, urllib.parse

out = sys.argv[1]
url = urllib.parse.urlsplit(os.environ["GOHAN_URL"])
token = os.environ["DEVICE_TOKEN"]
if url.scheme != "https":
    sys.exit("GOHAN_URL is not https")
print("url: https, port", url.port or 443, ", path given:", url.path not in ("", "/"))
today = datetime.datetime.now(datetime.timezone(datetime.timedelta(hours=9))).date().isoformat()


def get(path, auth, method="GET"):
    t = time.time()
    c = http.client.HTTPSConnection(url.hostname, url.port or 443, timeout=15, context=ssl.create_default_context())
    try:
        c.connect()
        cert, ver = c.sock.getpeercert(), c.sock.version()
        c.request(method, path, headers={"Authorization": "Bearer " + auth} if auth else {})
        r = c.getresponse()
        body = r.read()
        return r, body, cert, ver, round((time.time() - t) * 1000)
    finally:
        c.close()


meals = f"/api/meals?date={today}&days=3"
for i in range(3):
    r, body, cert, ver, ms = get(meals, token)
    print("meals:", r.status, len(body), "bytes", ms, "ms", ver, r.getheader("Content-Type"),
          "length" if r.getheader("Content-Length") else "chunked")
print("issuer:", {k: v for x in cert["issuer"] for k, v in x if k != "commonName"}, "until", cert["notAfter"])
fd = os.open(os.path.join(out, "meals.json"), os.O_WRONLY | os.O_CREAT | os.O_TRUNC, 0o600)
with os.fdopen(fd, "wb") as f:
    f.write(body)
if r.status == 200:
    d = json.loads(body)
    print("shape:", type(d).__name__, len(d), "dates; today first:", min(d) == today if d else None)
    rows = [m for v in d.values() for m in v]
    print("people per date:", [len(v) for v in d.values()], "name length max:", max(len(m["user_name"]) for m in rows))
    print("names with non-ASCII:", any(ord(c) > 126 for m in rows for c in m["user_name"]))
    print("fields:", sorted(rows[0]), "values seen:", sorted({m[k] for m in rows for k in ("lunch", "dinner", "defaultLunch", "defaultDinner")}))
for name, path, auth in (("no token", meals, None), ("wrong token", meals, "x" * 64),
                         ("token, other path", f"/api/cook-schedules?date={today}&days=3", token)):
    r, *_ = get(path, auth)
    print(name + ":", r.status)
