#!/usr/bin/env python3
"""phase04b Step 2: 回路図の最初の版(docs/hw/kicad/kyou-board.kicad_sch)を作ったスクリプト。記録として残す。

  gen_first_schematic.py <kyou-board.kicad_sym> <出力.kicad_sch>

以後の正は .kicad_sch(docs/results/phase04b.md 決めること 4)。このスクリプトで作り直さない。
- ピンから短い線を外に引き、線の先にラベル(SCL、SDA)と電源シンボル(+3V3、GND)を置く
- DevKitC のシンボルは、ピンを実物のピン配置図の向きに並べ替えたもの(devkitc_pinout.py)
- 電源のネットに PWR_FLAG(USB から給電される)。使わないピンには no_connect
"""
import os, re, sys, uuid
sys.path.insert(0, os.path.dirname(__file__))
from gen_sch import lib_symbol, KICAD_SYM  # noqa: E402

U = lambda: str(uuid.uuid4())
ROOT = U()
items = []
F = "(effects (font (size 1.27 1.27)){})"

def prop(name, value, x, y, ang=0, hide=False, just=""):
    extra = (" (justify %s)" % just if just else "") + (" (hide yes)" if hide else "")
    return '(property "%s" "%s" (at %g %g %d) %s)' % (name, value, x, y, ang, F.format(extra))

def place(lib_id, ref, value, x, y, pinnums, rot=0, ref_at=None, val_at=None, hide_ref=False, val_ang=0, val_just=""):
    rx, ry = ref_at or (x, y - 3.81)
    vx, vy = val_at or (x, y + 3.81)
    pin_s = " ".join('(pin "%s" (uuid "%s"))' % (n, U()) for n in pinnums)
    items.append('(symbol (lib_id "%s") (at %g %g %d) (unit 1) (exclude_from_sim no) (in_bom yes) (on_board yes) (dnp no) (uuid "%s")\n  %s\n  %s\n  %s\n  %s\n  %s\n  (instances (project "kyou-board" (path "/%s" (reference "%s") (unit 1)))))' % (
        lib_id, x, y, rot, U(),
        prop("Reference", ref, rx, ry, hide=hide_ref, just="left" if not hide_ref and ref_at else ""),
        prop("Value", value, vx, vy, ang=val_ang, just=val_just),
        prop("Footprint", "", x, y, hide=True), prop("Datasheet", "", x, y, hide=True), pin_s, ROOT, ref))

def wire(a, b):
    items.append('(wire (pts (xy %g %g) (xy %g %g)) (stroke (width 0) (type default)) (uuid "%s"))' % (a[0], a[1], b[0], b[1], U()))

def label(net, p, left):
    items.append('(label "%s" (at %g %g %d) (effects (font (size 1.27 1.27)) (justify %s bottom)) (uuid "%s"))' % (
        net, p[0], p[1], 180 if left else 0, "right" if left else "left", U()))

def text(s, x, y):
    items.append('(text "%s" (exclude_from_sim no) (at %g %g 0) (effects (font (size 1.27 1.27)) (justify left top)) (uuid "%s"))' % (s, x, y, U()))

def pin_points(raw):
    out = {}
    for m in re.finditer(r'\(pin \w+ \w+\s*\(at ([-\d.]+) ([-\d.]+) ([-\d.]+)\).*?\(number "([^"]*)"', raw, re.S):
        out[m.group(4)] = (float(m.group(1)), float(m.group(2)), int(float(m.group(3))))
    return out

def at(sx, sy, p):  # シンボルの座標(y 上向き)→ 回路図(y 下向き)。外向きの向き
    d = {0: (-1, 0), 180: (1, 0), 90: (0, 1), 270: (0, -1)}[p[2]]
    return (round(sx + p[0], 2), round(sy - p[1], 2)), d

def step(p, d, n):
    return (round(p[0] + d[0] * n, 2), round(p[1] + d[1] * n, 2))

n_pwr = [0]
def power(net, p, rot, val_at, val_just=""):
    n_pwr[0] += 1
    place("power:" + net, "#PWR%02d" % n_pwr[0], net, p[0], p[1], ["1"], rot=rot, hide_ref=True, val_at=val_at, val_just=val_just)

n_flg = [0]
def flag(p, rot, val_at, val_just=""):
    n_flg[0] += 1
    place("power:PWR_FLAG", "#FLG%02d" % n_flg[0], "PWR_FLAG", p[0], p[1], ["1"], rot=rot, hide_ref=True, val_at=val_at, val_just=val_just)

def main():
    lib_path, out = sys.argv[1:3]
    esp_lib, esp_raw = lib_symbol(lib_path, "ESP32-DevKitC", "kyou-board")
    conn_lib, conn_raw = lib_symbol(KICAD_SYM + "/Connector_Generic.kicad_sym", "Conn_01x04", "Connector_Generic")
    libs = [esp_lib, conn_lib] + [lib_symbol(KICAD_SYM + "/power.kicad_sym", n, "power")[0] for n in ("+3V3", "GND", "PWR_FLAG")]
    ep, cp = pin_points(esp_raw), pin_points(conn_raw)

    EX, EY = 160.02, 104.14
    place("kyou-board:ESP32-DevKitC", "U1", "ESP32-DevKitC-VE", EX, EY, ep.keys(),
          ref_at=(EX - 30.48, EY - 30.48), val_at=(EX - 30.48, EY - 27.94), val_just="left")
    used = set()
    def junction(p):
        items.append('(junction (at %g %g) (diameter 0) (color 0 0 0 0) (uuid "%s"))' % (p[0], p[1], U()))
    # ピンの並びは実物のピン配置図の向き(左の列 1〜19、右の列 38〜20。scripts/probe/kicad/devkitc_pinout.py)
    # 3V3(左の列の 1 番、いちばん上): 左へ引いて上へ曲げ、+3V3。曲がり角に PWR_FLAG(左向き)
    p, d = at(EX, EY, ep["1"]); c = step(p, d, 5.08); e = (c[0], round(c[1] - 5.08, 2))
    wire(p, c); wire(c, e); power("+3V3", e, 0, (e[0], e[1] - 3.81)); flag(c, 90, (c[0] - 6.35, c[1]), "right")
    used.add("1")
    # GND(左の列の 14 番): 左へ引いて下へ曲げ、GND
    p, d = at(EX, EY, ep["14"]); c = step(p, d, 5.08); e = (c[0], round(c[1] + 5.08, 2))
    wire(p, c); wire(c, e); power("GND", e, 0, (e[0], e[1] + 3.81))
    used.add("14")
    # GND(右の列の 38 番と 32 番): SCL・SDA のラベルの外側まで右へ引き、縦の線でまとめて下へ。38 番の角に PWR_FLAG(上向き)
    p38, d = at(EX, EY, ep["38"]); c38 = step(p38, d, 15.24)
    p32, d = at(EX, EY, ep["32"]); c32 = step(p32, d, 15.24); e = (c32[0], round(c32[1] + 5.08, 2))
    wire(p38, c38); wire(c38, c32); wire(p32, c32); wire(c32, e); junction(c32)
    power("GND", e, 0, (e[0], e[1] + 3.81)); flag(c38, 0, (c38[0], c38[1] - 3.81))
    used |= {"32", "38"}
    # I2C(右の列の 36・37 番)
    for num, net in (("36", "SCL"), ("37", "SDA")):
        p, d = at(EX, EY, ep[num]); e = step(p, d, 5.08); wire(p, e); label(net, e, False); used.add(num)
    for num, pp in ep.items():
        if num not in used:
            p, _ = at(EX, EY, pp)
            items.append('(no_connect (at %g %g) (uuid "%s"))' % (p[0], p[1], U()))

    # OLED(4 ピン。モジュールの印字の順 GND, VCC, SCL, SDA)
    CX, CY = 91.44, 96.52
    place("Connector_Generic:Conn_01x04", "J1", "OLED 0.96in I2C (SSD1315)", CX, CY, cp.keys(),
          ref_at=(CX - 2.54, CY - 7.62), val_at=(CX - 2.54, CY + 10.16), val_just="left")
    # GND(1 番)と VCC(2 番)は隣り合うので、線の長さを変えて重ならないようにする:
    # 1 番は長く左へ引いて上の +3V3 と交わらない位置で下へ。2 番は短く左へ引いて上へ
    p1, d = at(CX, CY, cp["1"]); a = step(p1, d, 12.7); b = (a[0], round(a[1] + 12.7, 2))
    wire(p1, a); wire(a, b); power("GND", b, 0, (b[0], b[1] + 3.81))
    p2, d = at(CX, CY, cp["2"]); a = step(p2, d, 5.08); b = (a[0], round(a[1] - 7.62, 2))
    wire(p2, a); wire(a, b); power("+3V3", b, 0, (b[0], b[1] - 3.81))
    for num, net in (("3", "SCL"), ("4", "SDA")):
        p, d = at(CX, CY, cp[num]); e = step(p, d, 5.08); wire(p, e); label(net, e, True)
    text("J1: OLED モジュールのピン 1 GND, 2 VCC, 3 SCL, 4 SDA(印字の順)\\nI2C アドレス 0x3C。SCL・SDA のプルアップは ESP32 の内部プルアップ(モジュール上の抵抗の有無は不明)",
         25.4, 154.94)
    text("電源は ESP32-DevKitC の USB から。3V3 はボード上のレギュレータの出力", 25.4, 165.1)

    with open(out, "w") as f:
        f.write('(kicad_sch (version 20250114) (generator "eeschema") (generator_version "10.0") (uuid "%s") (paper "A4")\n' % ROOT)
        f.write('(title_block (title "kyou-board 試作機(ブレッドボード)") (rev "1") (comment 1 "OLED まで(phase04b)") (comment 2 "配置は docs/hw/wiring.md"))\n')
        f.write("(lib_symbols\n" + "\n".join(libs) + ")\n")
        f.write("\n".join(items))
        f.write('\n(sheet_instances (path "/" (page "1"))))\n')

if __name__ == "__main__":
    main()
