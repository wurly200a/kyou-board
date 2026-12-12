#!/usr/bin/env python3
"""ブレッドボードの配置(docs/hw/breadboard.toml)から図(SVG)を作り、配置のつながりが回路図と同じかを確かめる(ADR-0019、REQ-113)。

  breadboard.py <配置.toml> <ネットリスト> <図.svg> write   図を書き、つながりを確かめる
  breadboard.py <配置.toml> <ネットリスト> <図.svg> check   図が同じか、つながりが同じかを確かめる(違えば終了コード 1)

つながりの求め方: 同じ列の a〜f、同じ列の g〜l、電源レールの同じ区画、線の両端、部品の同じピンの足、
部品の中でつながっているピン(internal)をまとめる。回路図の各ネットの部品のピンが 1 つのまとまりに入り、
違うネットが同じまとまりに入らなければ一致。配置にない部品(ref)は照合しない。
"""
import re, sys, tomllib
from xml.sax.saxutils import escape

ROWS_TOP, ROWS_BOTTOM = "abcdef", "ghijkl"
P = 16                      # 穴の間隔(px)
X0, Y0 = 48, 40             # 1 列・a 段の穴の位置
FONT = "Noto Sans CJK JP, sans-serif"

# ---------- 穴 ----------

def parse_hole(h):
    m = re.fullmatch(r"([a-l])(\d+)", h)
    if m:
        return ("hole", m.group(1), int(m.group(2)))
    m = re.fullmatch(r"(rail-[a-z]+):(\d+)", h)
    if m:
        return ("rail", m.group(1), int(m.group(2)))
    raise ValueError("穴の書き方が違う: %r" % h)

def row_y(row):
    i = "abcdefghijkl".index(row)
    return Y0 + i * P + (P * 1.5 if i >= 6 else 0)     # a〜f と g〜l の間に溝

def rail_y(cfg, name):
    names = [r["name"] for r in cfg["rail"]]
    return row_y("l") + P * 1.6 + names.index(name) * P

def col_x(col):
    return X0 + (col - 1) * P

def xy(cfg, h):
    kind, a, col = parse_hole(h)
    return col_x(col), (row_y(a) if kind == "hole" else rail_y(cfg, a))

# ---------- 部品のピン ----------

def part_pins(part):
    """{ピン番号: [穴, ...]}"""
    pins = {}
    for k, v in part.get("pins", {}).items():
        pins[str(k)] = [v] if isinstance(v, str) else list(v)
    for r in part.get("pin_rows", []):
        _, row, col = parse_hole(r["start"])
        a, b = r["pins"]
        step = 1 if b >= a else -1
        for i, n in enumerate(range(a, b + step, step)):
            pins[str(n)] = ["%s%d" % (row, col + i)]
    return pins

# ---------- つながり ----------

class Groups:
    def __init__(self):
        self.p = {}
    def find(self, x):
        self.p.setdefault(x, x)
        while self.p[x] != x:
            self.p[x] = self.p[self.p[x]]
            x = self.p[x]
        return x
    def union(self, a, b):
        self.p[self.find(a)] = self.find(b)

def node(cfg, h):
    kind, a, col = parse_hole(h)
    if kind == "hole":
        return ("strip", "top" if a in ROWS_TOP else "bottom", col)
    for r in cfg["rail"]:
        if r["name"] == a:
            for i, (lo, hi) in enumerate(r["segments"]):
                if lo <= col <= hi:
                    return ("rail", a, i)
    raise ValueError("レールの区画にない: %r" % h)

def netlist(path):
    """{(ref, pin): ネット名}"""
    t = open(path).read()
    out = {}
    for m in re.finditer(r'\(net\s*\(code "\d+"\)\s*\(name "([^"]*)"\)(.*?)\n\t\t\)', t, re.S):
        for ref, pin in re.findall(r'\(ref "([^"]*)"\)\s*\(pin "([^"]*)"\)', m.group(2)):
            out[(ref, pin)] = m.group(1).lstrip("/")
    return out

def check_connectivity(cfg, net_of):
    errs = []
    g = Groups()
    used = {}
    for p in cfg["part"]:
        pins = part_pins(p)
        for pin, holes in pins.items():
            for h in holes:
                if h in used:
                    errs.append("穴 %s を %s と %s の %s が使っている" % (h, used[h], p["ref"], pin))
                used[h] = "%s の %s" % (p["ref"], pin)
                g.union(("pin", p["ref"], pin), node(cfg, h))
        for grp in p.get("internal", []):
            for a in grp[1:]:
                g.union(("pin", p["ref"], grp[0]), ("pin", p["ref"], a))
    for w in cfg["wire"]:
        for h in (w["from"], w["to"]):
            if parse_hole(h)[0] == "hole":
                if h in used:
                    errs.append("穴 %s を %s と線(%s)が使っている" % (h, used[h], w.get("note", "")))
                used[h] = "線(%s)" % w.get("note", "")
        g.union(node(cfg, w["from"]), node(cfg, w["to"]))
    refs = {p["ref"] for p in cfg["part"]}
    layout_pins = {(p["ref"], pin) for p in cfg["part"] for pin in part_pins(p)}
    for rp in sorted(layout_pins):
        if rp not in net_of:
            errs.append("回路図にないピン: %s の %s" % rp)
    by_net = {}
    for rp, net in net_of.items():
        if rp[0] in refs:
            if rp not in layout_pins:
                errs.append("配置にないピン: %s の %s(ネット %s)" % (rp[0], rp[1], net))
                continue
            by_net.setdefault(net, set()).add(g.find(("pin",) + rp))
    owner = {}
    for net, roots in sorted(by_net.items()):
        if len(roots) > 1:
            errs.append("ネット %s が配置では %d つに分かれている" % (net, len(roots)))
        for r in roots:
            if r in owner and owner[r] != net:
                errs.append("ネット %s と %s が配置ではつながっている" % (owner[r], net))
            owner.setdefault(r, net)
    return errs

# ---------- 図 ----------

def svg(cfg):
    cols = cfg["board"]["columns"]
    w = col_x(cols) + 90                     # 右にレールの名前
    last_rail = rail_y(cfg, cfg["rail"][-1]["name"])
    h = last_rail + 110
    o = ['<svg xmlns="http://www.w3.org/2000/svg" width="%d" height="%d" viewBox="0 0 %d %d" font-family="%s" font-size="10">' % (w, h, w, h, FONT),
         '<!-- docs/hw/breadboard.toml から scripts/run.sh schematic が書く。手で直さない -->',
         '<rect x="%g" y="%g" width="%g" height="%g" rx="6" fill="#f5f3ea" stroke="#999"/>' % (
             X0 - P, Y0 - P * 1.6, col_x(cols) - X0 + P * 2, last_rail - Y0 + P * 2.6)]
    # 溝
    o.append('<rect x="%g" y="%g" width="%g" height="%g" fill="#e2dfd2"/>' % (
        X0 - P * 0.5, row_y("f") + P * 0.55, col_x(cols) - X0 + P, P * 1.4))
    # 列の番号・段の文字
    for c in range(1, cols + 1):
        o.append('<text x="%g" y="%g" text-anchor="middle" fill="#2a6fb0">%d</text>' % (col_x(c), Y0 - P * 0.8, c))
        o.append('<text x="%g" y="%g" text-anchor="middle" fill="#2a6fb0">%d</text>' % (col_x(c), row_y("l") + P * 0.95, c))
    for r in ROWS_TOP + ROWS_BOTTOM:
        o.append('<text x="%g" y="%g" text-anchor="middle" fill="#2a6fb0">%s</text>' % (X0 - P * 0.75, row_y(r) + 3.5, r))
    # 穴
    for r in ROWS_TOP + ROWS_BOTTOM:
        for c in range(1, cols + 1):
            o.append('<rect x="%g" y="%g" width="4" height="4" fill="#555"/>' % (col_x(c) - 2, row_y(r) - 2))
    # 電源レール
    for rl in cfg["rail"]:
        y = rail_y(cfg, rl["name"])
        for lo, hi in rl["segments"]:
            o.append('<line x1="%g" y1="%g" x2="%g" y2="%g" stroke="%s" stroke-width="1.5"/>' % (
                col_x(lo) - P * 0.4, y + P * 0.45, col_x(hi) + P * 0.4, y + P * 0.45, rl["color"]))
            for c in range(lo, hi + 1):
                o.append('<rect x="%g" y="%g" width="4" height="4" fill="#555"/>' % (col_x(c) - 2, y - 2))
        o.append('<text x="%g" y="%g" fill="%s">%s</text>' % (col_x(cols) + P * 0.7, y + 3.5, rl["color"], escape(rl["label"])))
    # 部品
    for p in cfg["part"]:
        o += draw_part(cfg, p)
    # 線
    for wr in cfg["wire"]:
        (x1, y1), (x2, y2) = xy(cfg, wr["from"]), xy(cfg, wr["to"])
        dash = ' stroke-dasharray="6 3"' if wr["state"] == "予定" else ""
        o.append('<line x1="%g" y1="%g" x2="%g" y2="%g" stroke="#333" stroke-width="6" stroke-linecap="round"%s/>' % (x1, y1, x2, y2, dash))
        o.append('<line x1="%g" y1="%g" x2="%g" y2="%g" stroke="%s" stroke-width="4" stroke-linecap="round"%s/>' % (x1, y1, x2, y2, wr["color"], dash))
    # 凡例
    y = last_rail + P * 2.2
    o.append('<text x="%g" y="%g" font-size="11">同じ列の a〜f、同じ列の g〜l はそれぞれつながっている。電源レールは横につながる。</text>' % (X0 - P, y))
    o.append('<text x="%g" y="%g" font-size="11">実線 = 組んで確かめたもの。破線 = まだ組んでいないもの(予定)。部品の枠が点線のものは位置が推定。</text>' % (X0 - P, y + 16))
    o.append('</svg>')
    return "\n".join(o) + "\n"

def outline_style(p):
    return {"予定": ' stroke-dasharray="5 3"', "推定": ' stroke-dasharray="2 2"'}.get(p["state"], "")

def draw_part(cfg, p):
    pins = part_pins(p)
    pts = {pin: [xy(cfg, h) for h in holes] for pin, holes in pins.items()}
    allp = [q for v in pts.values() for q in v]
    xs, ys = [q[0] for q in allp], [q[1] for q in allp]
    st = outline_style(p)
    o = []
    kind = p["draw"]
    if kind == "module":
        o.append('<rect x="%g" y="%g" width="%g" height="%g" rx="4" fill="#3b6ea8" fill-opacity="0.25" stroke="#3b6ea8"%s/>' % (
            min(xs) - P * 0.6, min(ys) - P * 0.6, max(xs) - min(xs) + P * 1.2, max(ys) - min(ys) + P * 1.2, st))
        o.append('<text x="%g" y="%g" text-anchor="middle" font-size="13" fill="#1d3d63">%s</text>' % (
            (min(xs) + max(xs)) / 2, (min(ys) + max(ys)) / 2 + 4, escape(p["label"])))
        for pin, q in pts.items():
            x, y = q[0]
            o.append('<circle cx="%g" cy="%g" r="3.5" fill="#c9a227" stroke="#7a6010"/>' % (x, y))
            t = p.get("print", {}).get(pin)
            if t:
                dy = P * 0.95 if y < (min(ys) + max(ys)) / 2 else -P * 0.65
                o.append('<text x="%g" y="%g" text-anchor="middle" font-size="8" fill="#1d3d63">%s</text>' % (x, y + dy, escape(t)))
    elif kind == "oled":
        o.append('<rect x="%g" y="%g" width="%g" height="%g" rx="3" fill="#1a1a1a" fill-opacity="0.15" stroke="#333"%s/>' % (
            min(xs) - P * 0.6, min(ys) - P * 0.6, max(xs) - min(xs) + P * 1.2, P * 3.2, st))
        o.append('<text x="%g" y="%g" text-anchor="middle" font-size="11">%s</text>' % ((min(xs) + max(xs)) / 2, min(ys) + P * 2.1, escape(p["label"])))
        for pin, q in pts.items():
            x, y = q[0]
            o.append('<circle cx="%g" cy="%g" r="3.5" fill="#c9a227" stroke="#7a6010"/>' % (x, y))
            o.append('<text x="%g" y="%g" text-anchor="middle" font-size="7">%s</text>' % (x, y + P * 0.95, escape(p.get("print", {}).get(pin, pin))))
    elif kind == "tact":
        o.append('<rect x="%g" y="%g" width="%g" height="%g" rx="2" fill="#444" fill-opacity="0.85" stroke="#111"%s/>' % (
            min(xs) - P * 0.35, min(ys) - P * 0.35, max(xs) - min(xs) + P * 0.7, max(ys) - min(ys) + P * 0.7, st))
        o.append('<circle cx="%g" cy="%g" r="%g" fill="#222" stroke="#999"/>' % ((min(xs) + max(xs)) / 2, (min(ys) + max(ys)) / 2, P * 0.7))
        for x, y in allp:
            o.append('<circle cx="%g" cy="%g" r="2.5" fill="#bbb"/>' % (x, y))
        o.append('<text x="%g" y="%g" text-anchor="middle" font-size="10">%s</text>' % ((min(xs) + max(xs)) / 2, max(ys) + P * 1.05, escape(p["label"])))
    elif kind == "led":
        (xk, yk), (xa, ya) = pts["1"][0], pts["2"][0]
        cx, cy = (xk + xa) / 2, (yk + ya) / 2
        o.append('<line x1="%g" y1="%g" x2="%g" y2="%g" stroke="#888" stroke-width="1.5"/>' % (xk, yk, xa, ya))
        # 本体の絵の置き場所(body): "up"(既定。足の上の段)/ "on"(足の真上に重ねる。上の段に別の部品があるとき)
        if p.get("body") == "on":
            o.append('<circle cx="%g" cy="%g" r="%g" fill="#e53935" fill-opacity="0.85" stroke="#8b0000"%s/>' % (cx, cy, P * 0.55, st))
            # 足が隠れるので、A・K の列は名前に書く(下の段の外は列の番号なので、名前は本体の左に置く)
            col = lambda h: re.sub(r"^[a-l]", "", h)
            text = "%s(A %s・K %s 列)" % (p["label"], col(p["pins"]["2"]), col(p["pins"]["1"]))
            # 穴の上に重なるので、文字の後ろを板の色で塗る(幅の見積もり: 全角 10px、半角 5.5px)
            tx, w = min(xk, xa) - P * 0.6, sum(10 if ord(ch) > 0x7f else 5.5 for ch in text)
            o.append('<rect x="%g" y="%g" width="%g" height="12" fill="#f5f3ea"/>' % (tx - w, cy - 7, w + 2))
            o.append('<text x="%g" y="%g" text-anchor="end" font-size="10">%s</text>' % (tx, cy + 3, escape(text)))
        else:
            o.append('<circle cx="%g" cy="%g" r="%g" fill="#e53935" fill-opacity="0.85" stroke="#8b0000"%s/>' % (cx, cy - P * 0.6, P * 0.55, st))
            o.append('<text x="%g" y="%g" text-anchor="middle" font-size="8">A</text>' % (xa, ya + P * 0.85))
            o.append('<text x="%g" y="%g" text-anchor="middle" font-size="8">K</text>' % (xk, yk + P * 0.85))
            o.append('<text x="%g" y="%g" text-anchor="middle" font-size="10">%s</text>' % (cx, cy + P * 1.55, escape(p["label"])))
        for x, y in (pts["1"][0], pts["2"][0]):
            o.append('<circle cx="%g" cy="%g" r="2.5" fill="#bbb"/>' % (x, y))
    elif kind == "resistor":
        (x1, y1), (x2, y2) = pts["1"][0], pts["2"][0]
        cx, cy = (x1 + x2) / 2, (y1 + y2) / 2
        o.append('<line x1="%g" y1="%g" x2="%g" y2="%g" stroke="#888" stroke-width="1.5"/>' % (x1, y1, x2, y2))
        o.append('<rect x="%g" y="%g" width="%g" height="%g" rx="3" fill="#d8c9a3" stroke="#7a6a40"%s/>' % (cx - P * 0.9, cy - P * 0.3, P * 1.8, P * 0.6, st))
        o.append('<text x="%g" y="%g" text-anchor="end" font-size="9">%s</text>' % (min(x1, x2) - P * 0.4, cy + 3, escape(p["label"])))
        for x, y in (pts["1"][0], pts["2"][0]):
            o.append('<circle cx="%g" cy="%g" r="2.5" fill="#bbb"/>' % (x, y))
    else:
        raise ValueError("draw が違う: %r" % kind)
    return o

def main():
    toml_path, net_path, svg_path, mode = sys.argv[1:5]
    cfg = tomllib.load(open(toml_path, "rb"))
    rc = 0
    errs = check_connectivity(cfg, netlist(net_path))
    for e in errs:
        print("breadboard: %s" % e)
    if errs:
        print("breadboard: 配置(%s)のつながりが回路図と違う" % toml_path); rc = 1
    else:
        print("breadboard: connectivity matches the schematic: %s" % toml_path)
    want = svg(cfg)
    if mode == "write":
        open(svg_path, "w").write(want)
        print("breadboard: wrote %s" % svg_path)
    else:
        try:
            have = open(svg_path).read()
        except FileNotFoundError:
            have = None
        if have == want:
            print("breadboard: same: %s" % svg_path)
        else:
            print("breadboard: differs: %s" % svg_path); rc = 1
    return rc

if __name__ == "__main__":
    sys.exit(main())
