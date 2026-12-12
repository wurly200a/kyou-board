#!/usr/bin/env python3
"""phase04 Step 0 の調査用: ESP32-DevKitC と OLED(4 ピンのコネクタ)の最小の回路図をテキストで生成する。

  gen_sch.py <Espressif.kicad_sym> <出力.kicad_sch> [ok|bad]

ok:  OLED の GND/VCC/SCL/SDA を DevKitC の GND/3V3/GPIO22/GPIO23 につなぐ(docs/hw/wiring.md のとおり)。使わないピンは no_connect
bad: OLED の SDA をどこにもつながない(ERC が違反を出すはず)
配線は線を引かず、ピンの接続点にラベル・電源シンボルを置いてつなぐ。見た目は調査用で、整えていない。
"""
import re, sys, uuid

KICAD_SYM = "/usr/share/kicad/symbols"

def block(text, start):
    """text[start] の '(' から対応する ')' までを返す。"""
    depth = 0; i = start; instr = False
    while True:
        c = text[i]
        if instr:
            if c == '\\': i += 1
            elif c == '"': instr = False
        elif c == '"': instr = True
        elif c == '(': depth += 1
        elif c == ')':
            depth -= 1
            if depth == 0: return text[start:i + 1]
        i += 1

def lib_symbol(path, name, libname):
    t = open(path).read()
    b = block(t, t.index('(symbol "%s"' % name))
    return b.replace('(symbol "%s"' % name, '(symbol "%s:%s"' % (libname, name), 1), b

def pins(b):
    # (pin <type> <shape> (at x y a) ... (name "..." ...) (number "n" ...))
    out = {}
    for m in re.finditer(r'\(pin \w+ \w+\s*\(at ([-\d.]+) ([-\d.]+) [-\d.]+\).*?\(name "([^"]*)".*?\(number "([^"]*)"', b, re.S):
        out[m.group(4)] = (float(m.group(1)), float(m.group(2)), m.group(3))
    return out

U = lambda: str(uuid.uuid4())
ROOT = U()
instances = []
items = []

def place(lib_id, ref, value, x, y, pinnums=()):
    pin_s = "".join('(pin "%s" (uuid "%s"))' % (n, U()) for n in pinnums)
    items.append('''(symbol (lib_id "%s") (at %g %g 0) (unit 1) (exclude_from_sim no) (in_bom yes) (on_board yes) (dnp no) (uuid "%s")
  (property "Reference" "%s" (at %g %g 0) (effects (font (size 1.27 1.27))))
  (property "Value" "%s" (at %g %g 0) (effects (font (size 1.27 1.27))))
  (property "Footprint" "" (at %g %g 0) (effects (font (size 1.27 1.27)) (hide yes)))
  (property "Datasheet" "" (at %g %g 0) (effects (font (size 1.27 1.27)) (hide yes)))
  %s
  (instances (project "probe" (path "/%s" (reference "%s") (unit 1)))))''' % (
        lib_id, x, y, U(), ref, x, y - 5, value, x, y + 5, x, y, x, y, pin_s, ROOT, ref))

def at_pin(sx, sy, p):  # シンボルの座標(y 上向き)→ 回路図の座標(y 下向き)
    return round(sx + p[0], 2), round(sy - p[1], 2)

def main():
    esp_sym, out, mode = sys.argv[1], sys.argv[2], (sys.argv[3] if len(sys.argv) > 3 else "ok")
    esp_lib, esp_raw = lib_symbol(esp_sym, "ESP32-DevKitC", "PCM_Espressif")
    conn_lib, conn_raw = lib_symbol(KICAD_SYM + "/Connector_Generic.kicad_sym", "Conn_01x04", "Connector_Generic")
    libs = [esp_lib, conn_lib]
    pw = {}
    for n in ("+3V3", "GND", "PWR_FLAG"):
        l, r = lib_symbol(KICAD_SYM + "/power.kicad_sym", n, "power"); libs.append(l); pw[n] = r
    ep, cp = pins(esp_raw), pins(conn_raw)
    EX, EY, CX, CY = 101.6, 101.6, 177.8, 88.9
    place("PCM_Espressif:ESP32-DevKitC", "U1", "ESP32-DevKitC-VE", EX, EY, ep.keys())
    place("Connector_Generic:Conn_01x04", "J1", "OLED 0.96in I2C (SSD1315)", CX, CY, cp.keys())
    pwr_n = [0]
    def power(name, x, y):
        pwr_n[0] += 1
        place("power:" + name, "#PWR%02d" % pwr_n[0] if name != "PWR_FLAG" else "#FLG%02d" % pwr_n[0], name, x, y, ["1"])
    def label(name, x, y):
        items.append('(label "%s" (at %g %g 0) (effects (font (size 1.27 1.27)) (justify left bottom)) (uuid "%s"))' % (name, x, y, U()))
    used = set()
    # OLED モジュールのピン順: 1 GND, 2 VCC, 3 SCL, 4 SDA(docs/hw/wiring.md)
    conn = {"1": "GND", "2": "+3V3", "3": "SCL", "4": "SDA"}
    esp = {"14": "GND", "32": "GND", "38": "GND", "1": "+3V3", "36": "SCL", "37": "SDA"}
    if mode == "bad":
        del conn["4"]
    for num, net in conn.items():
        x, y = at_pin(CX, CY, cp[num])
        (power if net in ("GND", "+3V3") else label)(net, x, y)
    for num, net in esp.items():
        x, y = at_pin(EX, EY, ep[num]); used.add(num)
        (power if net in ("GND", "+3V3") else label)(net, x, y)
    # 電源は USB から来るので、ネットに PWR_FLAG を立てる(ERC の power_in の駆動)
    for num in ("14", "1"):
        x, y = at_pin(EX, EY, ep[num]); power("PWR_FLAG", x, y)
    for num, p in ep.items():
        if num not in used:
            x, y = at_pin(EX, EY, p)
            items.append('(no_connect (at %g %g) (uuid "%s"))' % (x, y, U()))
    with open(out, "w") as f:
        f.write('(kicad_sch (version 20250114) (generator "kyou-board-probe") (generator_version "10.0") (uuid "%s") (paper "A4")\n' % ROOT)
        f.write("(lib_symbols\n" + "\n".join(libs) + ")\n")
        f.write("\n".join(items))
        f.write('\n(sheet_instances (path "/" (page "1"))))\n')

if __name__ == "__main__":
    main()
