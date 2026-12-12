#!/usr/bin/env python3
"""phase05b Step 6: 回路図に 2 個目のボタン(SW2)を足し、LED を GPIO32 に移した(記録として残す。ADR-0020)。

  add_button2.py <kyou-board.kicad_sch>   (その場で書き換える。add_button_led.py のあとの回路図に 1 回だけ)

- U1 の GPIO19(31 番)の先のラベルを LED → BTN2 にする
- U1 の GPIO32(7 番、左側)の未接続の印を外し、短い線の先に LED のラベルを置く
- 右側の D1・R1 の下に SW2(BTN2 → GND)を置く。シンボルは SW1 と同じ Switch:SW_Push(lib_symbols にある)
"""
import sys
sys.path.insert(0, __import__("os").path.dirname(__file__))
from gen_sch import block  # noqa: E402
from add_button_led import U, symbol, wire, label, gnd  # noqa: E402

def main():
    sch = sys.argv[1]
    s = open(sch).read()
    root = s[s.index('(uuid "') + 7:].split('"')[0]
    old = '(label "LED" (at 198.12 99.06 0)'
    assert s.count(old) == 1
    s = s.replace(old, '(label "BTN2" (at 198.12 99.06 0)')
    k = s.index('(no_connect\n\t\t(at 127 96.52)')
    s = s[:k] + s[k + len(block(s, k)):]
    items = [
        # U1 の GPIO32(左側): 短い線と LED のラベル
        wire(127, 96.52, 121.92, 96.52), label("LED", 121.92, 96.52, 180),
        # SW2: BTN2 → GND(押すと GPIO19 が Low)
        label("BTN2", 220.98, 119.38, 180), wire(220.98, 119.38, 226.06, 119.38),
        symbol(root, "Switch:SW_Push", "SW2", "Tact switch", 231.14, 119.38, 0, ["1", "2"], (231.14, 114.3), (231.14, 123.19)),
        wire(236.22, 119.38, 241.3, 119.38), wire(241.3, 119.38, 241.3, 121.92), gnd(root, "#PWR08", 241.3, 121.92),
    ]
    k = s.rindex('(sheet_instances')
    s = s[:k] + "\n\t".join(items) + "\n\t" + s[k:]
    old = "SW1・D1・R1: 外付けのボタンと LED(ADR-0018)。BTN = GPIO21(内部プルアップ、押すと Low)、LED = GPIO19(High で点灯)"
    assert old in s
    s = s.replace(old, "SW1・SW2・D1・R1: 外付けのボタン 2 個と LED(ADR-0020)。BTN = GPIO21、BTN2 = GPIO19(内部プルアップ、押すと Low)、LED = GPIO32(High で点灯)")
    open(sch, "w").write(s)

if __name__ == "__main__":
    main()
