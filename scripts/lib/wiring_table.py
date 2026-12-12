#!/usr/bin/env python3
"""回路図のネットリストから、ガイドの接続表(Markdown)を作る。ガイドの印の間を書き換えるか、印の間が同じかを確かめる(ADR-0017 の考えを表にも使う)。

  wiring_table.py <ネットリスト> <ガイド.md> write   印の間を書き換える
  wiring_table.py <ネットリスト> <ガイド.md> check   印の間が、ネットリストから作った表と同じか(違えば終了コード 1)

表の行は OLED(J1)のピンの番号の順。ESP32(U1)のピンは、GPIO なら基板の印字(番号)と GPIO 名、それ以外はピン名。
"""
import re, sys

BEGIN = "<!-- schematic: begin(scripts/run.sh schematic が回路図から書く。手で直さない) -->"
END = "<!-- schematic: end -->"

def nets(path):
    t = open(path).read()
    out = []
    for m in re.finditer(r'\(net\s*\(code "\d+"\)\s*\(name "([^"]*)"\)(.*?)\n\t\t\)', t, re.S):
        nodes = []
        for ref, pin, func in re.findall(r'\(ref "([^"]*)"\)\s*\(pin "([^"]*)"\)\s*\(pinfunction "([^"]*)"', m.group(2)):
            name = func[: -len("_" + pin)] if func.endswith("_" + pin) else func
            nodes.append((ref, pin, name))
        out.append((m.group(1).lstrip("/"), nodes))
    return out

def esp_label(name):
    g = re.fullmatch(r"GPIO(\d+)", name)
    return "%s(GPIO%s)" % (g.group(1), g.group(1)) if g else name

def table(path):
    rows = []
    for net, nodes in nets(path):
        for ref, pin, name in nodes:
            if ref != "J1":
                continue
            esp = []
            for r, p, n in nodes:
                if r == "U1" and esp_label(n) not in esp:
                    esp.append(esp_label(n))
            rows.append((int(pin), name, net, "、".join(esp) or "(なし)"))
    rows.sort()
    lines = ["| OLED のピン | 信号(回路図のネット) | ESP32 のピン(基板の印字) |", "|---|---|---|"]
    lines += ["| %d %s | %s | %s |" % r for r in rows]
    return "\n".join(lines)

def main():
    net, guide, mode = sys.argv[1:4]
    g = open(guide).read()
    i, j = g.find(BEGIN), g.find(END)
    if i < 0 or j < 0:
        print("wiring-table: %s に印がありません(%s … %s)" % (guide, BEGIN, END)); return 1
    want = BEGIN + "\n\n" + table(net) + "\n\n" + END
    have = g[i:j + len(END)]
    if mode == "write":
        open(guide, "w").write(g[:i] + want + g[j + len(END):])
        print("wiring-table: wrote %s" % guide); return 0
    if have == want:
        print("wiring-table: same: %s" % guide); return 0
    print("wiring-table: differs: %s\n--- 回路図から作った表:\n%s" % (guide, table(net))); return 1

if __name__ == "__main__":
    sys.exit(main())
