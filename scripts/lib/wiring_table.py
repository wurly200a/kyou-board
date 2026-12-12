#!/usr/bin/env python3
"""回路図のネットリストから、ガイドの接続表(Markdown)を作る。ガイドの印の間を書き換えるか、印の間が同じかを確かめる(ADR-0017 の考えを表にも使う)。

  wiring_table.py <ネットリスト> <ガイド.md> write   印の間を書き換える
  wiring_table.py <ネットリスト> <ガイド.md> check   印の間が、ネットリストから作った表と同じか(違えば終了コード 1)

表の行は、ESP32(U1)以外の部品ごと(PARTS の順)に、ピンの番号の順。
「つながる先」は、同じネットの ESP32 のピン(GPIO なら基板の印字(番号)と GPIO 名、それ以外はピン名)。
ESP32 につながらないネットでは、ほかの部品のピン。
"""
import re, sys

BEGIN = "<!-- schematic: begin(scripts/run.sh schematic が回路図から書く。手で直さない) -->"
END = "<!-- schematic: end -->"

def nets(path):
    t = open(path).read()
    out = []
    for m in re.finditer(r'\(net\s*\(code "\d+"\)\s*\(name "([^"]*)"\)(.*?)\n\t\t\)', t, re.S):
        nodes = []
        # 抵抗などは pinfunction がない(ピンに名前がない)
        for ref, pin, func in re.findall(r'\(ref "([^"]*)"\)\s*\(pin "([^"]*)"\)(?:\s*\(pinfunction "([^"]*)")?', m.group(2)):
            name = func[: -len("_" + pin)] if func.endswith("_" + pin) else func
            nodes.append((ref, pin, name))
        out.append((m.group(1).lstrip("/"), nodes))
    return out

def esp_label(name):
    # 別名つきのピン名("32K_XP/GPIO32/ADC1_CH4" など)からも GPIO 名を取り出す
    g = next((m for m in (re.fullmatch(r"GPIO(\d+)", part) for part in name.split("/")) if m), None)
    return "%s(GPIO%s)" % (g.group(1), g.group(1)) if g else name

# 表に出す部品(回路図の参照番号)と、表での呼び方
PARTS = [("J1", "OLED"), ("SW1", "タクトスイッチ"), ("SW2", "タクトスイッチ"), ("D1", "LED"), ("R1", "抵抗")]
# ピンの名前の言い換え(LED は足の長さで見分ける)
PIN_NAMES = {("D1", "A"): "A(アノード、長い足)", ("D1", "K"): "K(カソード、短い足)"}

def pin_label(ref, pin, name):
    name = PIN_NAMES.get((ref, name), name)
    return pin if not name or name == pin else "%s %s" % (pin, name)

def table(path):
    order = {ref: k for k, (ref, _) in enumerate(PARTS)}
    rows = []
    for net, nodes in nets(path):
        for ref, pin, name in nodes:
            if ref not in order:
                continue
            esp = []
            for r, p, n in nodes:
                if r == "U1" and esp_label(n) not in esp:
                    esp.append(esp_label(n))
            others = ["%s の %s" % (r, n or p) for r, p, n in nodes if r not in ("U1", ref)]
            rows.append((order[ref], int(pin), ref, pin_label(ref, pin, name), net, "、".join(esp or others) or "(なし)"))
    rows.sort()
    names = dict(PARTS)
    lines = ["| 部品 | ピン | 信号(回路図のネット) | つながる先(ESP32 は基板の印字) |", "|---|---|---|---|"]
    lines += ["| %s(%s) | %s | %s | %s |" % (names[ref], ref, pl, net, to) for _, _, ref, pl, net, to in rows]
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
