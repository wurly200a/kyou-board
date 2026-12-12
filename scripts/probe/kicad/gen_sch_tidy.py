#!/usr/bin/env python3
"""phase04b Step 0 の調査用: 読める形の回路図を生成できるかを試す(gen_sch.py の続き)。

  gen_sch_tidy.py <ライブラリ.kicad_sym> <ライブラリ名> <出力.kicad_sch>

- DevKitC のシンボルは <ライブラリ.kicad_sym> の中の ESP32-DevKitC を、<ライブラリ名>:ESP32-DevKitC として使う
- 使うピンからは短い線(5.08mm)を外に引き、線の先にネットのラベル・電源シンボルを置く(ピンの上に重ねない)
- OLED のコネクタは DevKitC の左に置き、同じく線の先にラベル・電源シンボル
"""
import sys, uuid
sys.path.insert(0, __import__("os").path.dirname(__file__))
from gen_sch import block, lib_symbol, pins, KICAD_SYM  # noqa: E402

U = lambda: str(uuid.uuid4())
ROOT = U()
items = []
STUB = 5.08

def place(lib_id, ref, value, x, y, pinnums=(), rot=0, ref_at=None, val_at=None, hide_ref=False):
    rx, ry = ref_at or (x, y - 3.81)
    vx, vy = val_at or (x, y + 3.81)
    pin_s = "".join('(pin "%s" (uuid "%s"))' % (n, U()) for n in pinnums)
    items.append('''(symbol (lib_id "%s") (at %g %g %d) (unit 1) (exclude_from_sim no) (in_bom yes) (on_board yes) (dnp no) (uuid "%s")
  (property "Reference" "%s" (at %g %g 0) (effects (font (size 1.27 1.27)) %s))
  (property "Value" "%s" (at %g %g 0) (effects (font (size 1.27 1.27))))
  (property "Footprint" "" (at %g %g 0) (effects (font (size 1.27 1.27)) (hide yes)))
  (property "Datasheet" "" (at %g %g 0) (effects (font (size 1.27 1.27)) (hide yes)))
  %s
  (instances (project "kyou-board" (path "/%s" (reference "%s") (unit 1)))))''' % (
        lib_id, x, y, rot, U(), ref, rx, ry, "(hide yes)" if hide_ref else "", value, vx, vy, x, y, x, y, pin_s, ROOT, ref))

def wire(x1, y1, x2, y2):
    items.append('(wire (pts (xy %g %g) (xy %g %g)) (stroke (width 0) (type default)) (uuid "%s"))' % (x1, y1, x2, y2, U()))

def pin_end(sx, sy, p):
    """ピンの接続点(回路図の座標)と、外向きの向き(dx, dy)。p = (x, y, 角度) はシンボルの座標(y 上向き)。"""
    x, y = round(sx + p[0], 2), round(sy - p[1], 2)
    ang = p[3]
    # ピンの角度は、接続点から本体への向き。外向きはその逆
    d = {0: (-1, 0), 180: (1, 0), 90: (0, 1), 270: (0, -1)}[ang]
    return x, y, d

pwr = [0]
def terminate(net, x, y, d):
    ex, ey = round(x + d[0] * STUB, 2), round(y + d[1] * STUB, 2)
    wire(x, y, ex, ey)
    if net in ("GND", "+3V3"):
        pwr[0] += 1
        # 電源シンボルは線の先に、外向きに回して置く(曲げると隣のピンの線と重なり、短絡になる)。
        # 回転は画面で反時計回り。GND は既定で下向き、+3V3 は上向き
        left = d[0] < 0
        rot = {("GND", True): 270, ("GND", False): 90, ("+3V3", True): 90, ("+3V3", False): 270}[(net, left)]
        vx = ex + (-5.08 if left else 5.08)
        place("power:" + net, "#PWR%02d" % pwr[0], net, ex, ey, ["1"], rot=rot, hide_ref=True, val_at=(vx, ey))
        return ex, ey
    # ラベルの文字は線の外側へ
    angle = 180 if d[0] < 0 else 0
    just = "right" if d[0] < 0 else "left"
    items.append('(label "%s" (at %g %g %d) (effects (font (size 1.27 1.27)) (justify %s bottom)) (uuid "%s"))' % (net, ex, ey, angle, just, U()))
    return ex, ey

def main():
    lib_path, lib_name, out = sys.argv[1:4]
    esp_lib, esp_raw = lib_symbol(lib_path, "ESP32-DevKitC", lib_name)
    conn_lib, conn_raw = lib_symbol(KICAD_SYM + "/Connector_Generic.kicad_sym", "Conn_01x04", "Connector_Generic")
    libs = [esp_lib, conn_lib]
    for n in ("+3V3", "GND", "PWR_FLAG"):
        libs.append(lib_symbol(KICAD_SYM + "/power.kicad_sym", n, "power")[0])
    import re
    def pins4(b):
        out = {}
        for m in re.finditer(r'\(pin \w+ \w+\s*\(at ([-\d.]+) ([-\d.]+) ([-\d.]+)\).*?\(number "([^"]*)"', b, re.S):
            out[m.group(4)] = (float(m.group(1)), float(m.group(2)), None, int(float(m.group(3))))
        return out
    ep, cp = pins4(esp_raw), pins4(conn_raw)
    EX, EY, CX, CY = 152.4, 101.6, 88.9, 76.2
    place(lib_name + ":ESP32-DevKitC", "U1", "ESP32-DevKitC-VE", EX, EY, ep.keys(), ref_at=(EX, EY - 40.64), val_at=(EX, EY + 40.64))
    place("Connector_Generic:Conn_01x04", "J1", "OLED 0.96in I2C (SSD1315)", CX, CY, cp.keys(), ref_at=(CX, CY - 5.08), val_at=(CX, CY + 10.16))
    conn = {"1": "GND", "2": "+3V3", "3": "SCL", "4": "SDA"}
    esp = {"1": "+3V3", "14": "GND", "32": "GND", "38": "GND", "36": "SCL", "37": "SDA"}
    flags = {}
    for num, net in conn.items():
        x, y, d = pin_end(CX, CY, cp[num]); terminate(net, x, y, d)
    for num, net in esp.items():
        x, y, d = pin_end(EX, EY, ep[num]); ex, ey = terminate(net, x, y, d)
        if net in ("GND", "+3V3") and net not in flags:
            flags[net] = (ex, ey)
    # 電源は USB から来る。ネットに PWR_FLAG を 1 つずつ(ERC の power_in の駆動)
    for i, (net, (x, y)) in enumerate(flags.items()):
        place("power:PWR_FLAG", "#FLG%02d" % (i + 1), "PWR_FLAG", x, y, ["1"], hide_ref=True, val_at=(x, y - 3.81))
    for num, p in ep.items():
        if num not in esp:
            x, y, _ = pin_end(EX, EY, p)
            items.append('(no_connect (at %g %g) (uuid "%s"))' % (x, y, U()))
    with open(out, "w") as f:
        f.write('(kicad_sch (version 20250114) (generator "kyou-board-probe") (generator_version "10.0") (uuid "%s") (paper "A4")\n' % ROOT)
        f.write('(title_block (title "kyou-board") (comment 1 "probe: tidy layout"))\n')
        f.write("(lib_symbols\n" + "\n".join(libs) + ")\n")
        f.write("\n".join(items))
        f.write('\n(sheet_instances (path "/" (page "1"))))\n')

main()
