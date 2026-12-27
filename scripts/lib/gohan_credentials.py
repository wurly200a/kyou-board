# go-han の接続先とトークンのヘッダを作る(REQ-010、ADR-0024 と同じ渡し方)。値は環境変数 GOHAN_URL / DEVICE_TOKEN(scripts/run.sh が .env.local から読む)。
#   python3 -I scripts/lib/gohan_credentials.py <出力のヘッダ>
# 両方あれば有効、両方なければ無効(空の文字列)。片方だけ・https でない接続先は失敗させる(本体は http を使わない)。
# 値は表示しない。標準出力には "go-han: none" か "go-han: from .env.local" だけを出す
import os
import sys
import urllib.parse

out = sys.argv[1]
url = os.environ.get("GOHAN_URL", "").strip().rstrip("/")
token = os.environ.get("DEVICE_TOKEN", "").strip()


def fail(message: str) -> None:
    print("go-han: " + message, file=sys.stderr)
    sys.exit(1)


if bool(url) != bool(token):
    fail("GOHAN_URL と DEVICE_TOKEN は、両方書くか、両方書かないでください(.env.local)")
if url:
    try:
        parts = urllib.parse.urlsplit(url)
        ok = parts.scheme == "https" and parts.hostname and not (parts.path or parts.query or parts.fragment or parts.username)
    except ValueError:
        ok = False
    if not ok:
        fail("GOHAN_URL は https:// で始まる、パスのない URL にしてください(.env.local)")
    if any(not 0x21 <= ord(c) <= 0x7E for c in url + token):
        fail("GOHAN_URL と DEVICE_TOKEN に、空白・改行・日本語は使えません(.env.local)")


def c_string(s: str) -> str:
    return '"' + "".join(f"\\{b:03o}" for b in s.encode("utf-8")) + '"'


text = (
    "// 生成物(scripts/lib/gohan_credentials.py)。コミットしない。値は .env.local から\n"
    "#pragma once\n"
    f"#define KYOU_GOHAN_URL {c_string(url)}\n"
    f"#define KYOU_GOHAN_TOKEN {c_string(token)}\n"
)
os.makedirs(os.path.dirname(out), exist_ok=True)
old = None
if os.path.exists(out):
    with open(out, encoding="utf-8") as f:
        old = f.read()
if old != text:
    fd = os.open(out, os.O_WRONLY | os.O_CREAT | os.O_TRUNC, 0o600)
    with os.fdopen(fd, "w", encoding="utf-8") as f:
        f.write(text)
print("go-han: " + ("from .env.local" if url else "none"))
