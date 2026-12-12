#!/usr/bin/env python3
"""phase04c Step 2: OLED モジュール(4 ピン、I2C)のシンボルを、KiCad 公式の Conn_01x04 から作った(記録として残す)。

  oled_symbol.py <kyou-board.kicad_sym>   (その場で書き足す。KiCad のイメージの中で動かす)

変えたこと: 名前を OLED_I2C_4pin に、ピンの名前を Pin_1〜4 から GND・VCC・SCL・SDA(写真のモジュールの印字の順)に、
ピンの名前を表示し、本体の枠を右に広げ(名前が入るように)、Value・Description を変えた。ピンの番号・位置・種類(passive)は変えない。
"""
import re, sys
sys.path.insert(0, __import__("os").path.dirname(__file__))
from gen_sch import block  # noqa: E402

SRC = "/usr/share/kicad/symbols/Connector_Generic.kicad_sym"
NAMES = {"1": "GND", "2": "VCC", "3": "SCL", "4": "SDA"}

def main():
    lib = sys.argv[1]
    t = open(SRC).read()
    b = block(t, t.index('(symbol "Conn_01x04"'))
    b = b.replace('"Conn_01x04', '"OLED_I2C_4pin')   # 本体と、中の "Conn_01x04_1_1" など
    b = re.sub(r'\(pin_names\s*\(offset 1\.016\)\s*\(hide yes\)\s*\)', '(pin_names\n\t\t\t(offset 1.016)\n\t\t)', b)
    b = b.replace('(property "Value" "OLED_I2C_4pin"', '(property "Value" "OLED_I2C_4pin"', 1)
    b = re.sub(r'\(property "Description" "[^"]*"', '(property "Description" "0.96in 128x64 OLED module, I2C, 4 pins (GND, VCC, SCL, SDA). Derived from KiCad Connector_Generic:Conn_01x04"', b)
    b = re.sub(r'\(property "ki_keywords" "[^"]*"', '(property "ki_keywords" "OLED SSD1306 SSD1315 I2C"', b)
    b = re.sub(r'\(rectangle\s*\(start -1\.27 3\.81\)\s*\(end 1\.27 -6\.35\)', '(rectangle\n\t\t\t\t(start -1.27 3.81)\n\t\t\t\t(end 7.62 -6.35)', b)
    for num, name in NAMES.items():
        b, n = re.subn(r'(\(name ")Pin_%s(".*?\(number "%s")' % (num, num), r'\g<1>%s\g<2>' % name, b, flags=re.S)
        assert n == 1, num
    s = open(lib).read()
    assert '"OLED_I2C_4pin"' not in s
    i = s.rindex(')')
    open(lib, 'w').write(s[:i].rstrip('\n') + '\n\t' + b + '\n)\n')

if __name__ == "__main__":
    main()
