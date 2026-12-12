#!/usr/bin/env python3
"""phase05b Step 2: 回路図に外付けのボタン(SW1)・LED(D1)・抵抗(R1)を足した(記録として残す)。

  add_button_led.py <kyou-board.kicad_sch> <Device.kicad_sym> <Switch.kicad_sym>   (その場で書き換える)

- シンボルは KiCad 公式の Switch:SW_Push、Device:LED、Device:R(KiCad 10.0.8 のイメージの /usr/share/kicad/symbols から)。回路図の lib_symbols に写す
- U1 の GPIO21(BTN)と GPIO19(LED)の未接続の印を外し、短い線の先にラベルを置く(SDA・SCL と同じ形)
- 右側に SW1(BTN → GND)と D1・R1(LED → アノード、カソード(LED_K)→ 470 Ω → GND)を置き、同じ名前のラベルでつなぐ(ADR-0018)
"""
import sys, uuid
sys.path.insert(0, __import__("os").path.dirname(__file__))
from gen_sch import block  # noqa: E402

U = lambda: str(uuid.uuid4())

def lib_copy(lib_text, name, lib):
    b = block(lib_text, lib_text.index('(symbol "%s"' % name))
    return b.replace('(symbol "%s"' % name, '(symbol "%s:%s"' % (lib, name), 1).replace('\n', '\n\t')

def prop(key, value, x, y, hide=False, rot=0):
    return '(property "%s" "%s" (at %g %g %d) %s(effects (font (size 1.27 1.27))))' % (
        key, value, x, y, rot, "(hide yes) " if hide else "")

def symbol(root, lib_id, ref, value, x, y, rot, pins, ref_at, val_at, hide_ref=False, field_rot=0):
    ps = "".join('(pin "%s" (uuid "%s"))' % (p, U()) for p in pins)
    return ('(symbol (lib_id "%s") (at %g %g %d) (unit 1) (body_style 1) (exclude_from_sim no) (in_bom yes) (on_board yes) '
            '(in_pos_files yes) (dnp no) (uuid "%s") %s %s %s %s %s (instances (project "kyou-board" (path "/%s" (reference "%s") (unit 1)))))') % (
        lib_id, x, y, rot, U(), prop("Reference", ref, *ref_at, hide=hide_ref, rot=field_rot), prop("Value", value, *val_at, rot=field_rot),
        prop("Footprint", "", x, y, hide=True), prop("Datasheet", "", x, y, hide=True), ps, root, ref)

def wire(x1, y1, x2, y2):
    return '(wire (pts (xy %g %g) (xy %g %g)) (stroke (width 0) (type default)) (uuid "%s"))' % (x1, y1, x2, y2, U())

def label(name, x, y, rot):
    j = "left" if rot == 0 else "right"
    return '(label "%s" (at %g %g %d) (effects (font (size 1.27 1.27)) (justify %s bottom)) (uuid "%s"))' % (name, x, y, rot, j, U())

def gnd(root, ref, x, y):
    return symbol(root, "power:GND", ref, "GND", x, y, 0, ["1"], (x, y - 3.81), (x, y + 3.81), hide_ref=True)

def main():
    sch, dev, sw = sys.argv[1:4]
    s = open(sch).read()
    dev_t, sw_t = open(dev).read(), open(sw).read()
    root = s[s.index('(uuid "') + 7:].split('"')[0]
    # lib_symbols に写す(閉じ括弧の直前)
    i = s.index('(lib_symbols')
    lib_end = i + len(block(s, i)) - 1
    libs = "".join("\t" + lib_copy(t, n, l) + "\n\t" for t, n, l in
                   [(sw_t, "SW_Push", "Switch"), (dev_t, "LED", "Device"), (dev_t, "R", "Device")])
    s = s[:lib_end] + libs + s[lib_end:]
    # GPIO21(93.98)・GPIO19(99.06)の未接続の印を外す
    for y in ("93.98", "99.06"):
        k = s.index('(no_connect\n\t\t(at 193.04 %s)' % y)
        s = s[:k] + s[k + len(block(s, k)):]
    items = [
        # U1 側: 短い線とラベル
        wire(193.04, 93.98, 198.12, 93.98), label("BTN", 198.12, 93.98, 0),
        wire(193.04, 99.06, 198.12, 99.06), label("LED", 198.12, 99.06, 0),
        # SW1: BTN → GND(押すと GPIO21 が Low)
        label("BTN", 220.98, 88.9, 180), wire(220.98, 88.9, 226.06, 88.9),
        symbol(root, "Switch:SW_Push", "SW1", "Tact switch", 231.14, 88.9, 0, ["1", "2"], (231.14, 83.82), (231.14, 92.71)),
        wire(236.22, 88.9, 241.3, 88.9), wire(241.3, 88.9, 241.3, 91.44), gnd(root, "#PWR06", 241.3, 91.44),
        # D1・R1: LED → アノード、カソード → 470 Ω → GND(High で点灯)
        label("LED", 215.9, 104.14, 180), wire(215.9, 104.14, 218.44, 104.14),
        symbol(root, "Device:LED", "D1", "LED red", 222.25, 104.14, 180, ["1", "2"], (222.25, 99.06), (222.25, 107.95)),
        wire(226.06, 104.14, 234.95, 104.14), label("LED_K", 227.33, 104.14, 0),
        # 横にした R は、文字も 90 度にしないと縦に出る
        symbol(root, "Device:R", "R1", "470", 238.76, 104.14, 90, ["1", "2"], (238.76, 100.33), (238.76, 107.95), field_rot=90),
        wire(242.57, 104.14, 246.38, 104.14), wire(246.38, 104.14, 246.38, 106.68), gnd(root, "#PWR07", 246.38, 106.68),
        '(text "SW1・D1・R1: 外付けのボタンと LED(ADR-0018)。BTN = GPIO21(内部プルアップ、押すと Low)、LED = GPIO19(High で点灯)" '
        '(exclude_from_sim no) (at 25.4 172.72 0) (effects (font (size 1.27 1.27)) (justify left bottom)) (uuid "%s"))' % U(),
    ]
    k = s.rindex('(sheet_instances')
    s = s[:k] + "\n\t".join(items) + "\n\t" + s[k:]
    s = s.replace('(comment 1 "OLED まで(phase04b)")', '(comment 1 "OLED、ボタン、LED(phase05b)")')
    open(sch, "w").write(s)

if __name__ == "__main__":
    main()
