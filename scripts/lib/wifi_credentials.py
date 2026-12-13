# Wi-Fi の認証情報のヘッダを作る(REQ-110、ADR-0024)。値は環境変数 KYOU_WIFI_SSID / KYOU_WIFI_PASSWORD(scripts/run.sh が .env.local から読む)。
#   python3 -I scripts/lib/wifi_credentials.py <出力のヘッダ>
# 値は表示しない。C の文字列は 8 進のエスケープで書く(どんな文字でも壊れない)。中身が変わらなければ書き換えない(再ビルドを避ける)。
# 標準出力には "wifi credentials: none" か "wifi credentials: from .env.local" だけを出す
import os
import sys

out = sys.argv[1]
ssid = os.environ.get("KYOU_WIFI_SSID", "")
password = os.environ.get("KYOU_WIFI_PASSWORD", "")


def c_string(s: str) -> str:
    return '"' + "".join(f"\\{b:03o}" for b in s.encode("utf-8")) + '"'


text = (
    "// 生成物(scripts/lib/wifi_credentials.py)。コミットしない。値は .env.local から\n"
    "#pragma once\n"
    f"#define KYOU_WIFI_SSID {c_string(ssid)}\n"
    f"#define KYOU_WIFI_PASSWORD {c_string(password)}\n"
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
print("wifi credentials: " + ("from .env.local" if ssid else "none"))
