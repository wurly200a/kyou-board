#!/usr/bin/env python3
"""phase04c Step 2: 回路図の J1 を、Connector_Generic:Conn_01x04 から kyou-board:OLED_I2C_4pin に替えた(記録として残す)。

  swap_j1.py <kyou-board.kicad_sch> <kyou-board.kicad_sym>   (その場で書き換える)

回路図の中のシンボルの写し(lib_symbols)を差し替え、J1 の lib_id を変え、ピンの名前の注記を消す。ピンの番号と位置は同じなので、配線は変わらない。
"""
import sys
sys.path.insert(0, __import__("os").path.dirname(__file__))
from gen_sch import block  # noqa: E402

def main():
    sch, lib = sys.argv[1:3]
    s = open(sch).read()
    l = open(lib).read()
    new = block(l, l.index('(symbol "OLED_I2C_4pin"')).replace('(symbol "OLED_I2C_4pin"', '(symbol "kyou-board:OLED_I2C_4pin"', 1)
    # lib_symbols の中は 2 段深い字下げ
    new = new.replace('\n', '\n\t')
    i = s.index('(symbol "Connector_Generic:Conn_01x04"')
    old = block(s, i)
    s = s[:i] + new + s[i + len(old):]
    assert s.count('(lib_id "Connector_Generic:Conn_01x04")') == 1
    s = s.replace('(lib_id "Connector_Generic:Conn_01x04")', '(lib_id "kyou-board:OLED_I2C_4pin")')
    note = 'J1: OLED モジュールのピン 1 GND, 2 VCC, 3 SCL, 4 SDA(印字の順)\\n'
    assert note in s
    s = s.replace(note, 'J1: OLED モジュール(ピンの名前は印字の順)\\n')
    open(sch, 'w').write(s)

if __name__ == "__main__":
    main()
