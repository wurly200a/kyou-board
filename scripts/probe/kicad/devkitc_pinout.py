#!/usr/bin/env python3
"""phase04b Step 2: ESP32-DevKitC のシンボルのピンの位置を、実物のピン配置図の向きに並べ替えた(記録として残す)。

  devkitc_pinout.py <kyou-board.kicad_sym>   (その場で書き換える)

元は Espressif のライブラリ 4.0.0 から取り出したシンボル(docs/hw/kicad/README.md)。変えるのは見た目だけ:
- USB を下にした向き。左の列は上から 1〜19(3V3 … 5V)、右の列は上から 38〜20(GND … CLK)
- 隠していた GND のピン(32、38)も、それぞれの位置に出す
- 本体の枠、Reference・Value の位置。本体の中の大きな部品名の文字を消し、上端に「ANT」、下端に「USB」の文字を置いた
ピンの番号・名前・種類(電気的な性質)は変えない。
"""
import re, sys

PITCH, TOP, X = 2.54, 22.86, 33.02

def pos(num):
    n = int(num)
    if n <= 19:   # 左の列(J2): 上から 1 … 19。ピンは右(本体)を向く
        return -X, TOP - (n - 1) * PITCH, 0
    return X, TOP - (38 - n) * PITCH, 180   # 右の列(J3): 上から 38 … 20

def main():
    path = sys.argv[1]
    t = open(path).read()
    def repin(m):
        body = m.group(0)
        num = re.search(r'\(number "(\d+)"', body).group(1)
        x, y, a = pos(num)
        body = re.sub(r'\(at [-\d.]+ [-\d.]+ [-\d.]+\)', '(at %g %g %d)' % (x, y, a), body, count=1)
        return body.replace('(hide yes)\n', '', 1) if '(hide yes)' in body.split('(name')[0] else body
    # pin の S 式(ピンの中に入れ子の括弧があるので、次の pin / 終わりまでを 1 つとして扱う)
    t = re.sub(r'\(pin \w+ \w+\s*\(at [^)]*\)(?:(?!\(pin ).)*?\(number "\d+"\s*\(effects\s*\(font\s*\(size [\d.]+ [\d.]+\)\s*\)\s*\)\s*\)', repin, t, flags=re.S)
    t = re.sub(r'\(rectangle\s*\(start -30\.48 33\.02\)\s*\(end 30\.48 -33\.02\)', '(rectangle\n\t\t\t\t(start -30.48 25.4)\n\t\t\t\t(end 30.48 -25.4)', t)
    t = re.sub(r'(\(property "Reference" "U"\s*\(at )-30\.48 38\.1 0\)', r'\g<1>-30.48 30.48 0)', t)
    t = re.sub(r'(\(property "Value" "[^"]*"\s*\(at )-30\.48 35\.56 0\)', r'\g<1>-30.48 27.94 0)', t)
    # 本体の中の大きな部品名は、左右のピン名に重なるので消す(部品名は Value に出る)
    t, n = re.subn(r'\t*\(text "ESP32-DevKitC"\s*\(at -2\.54 -20\.32 0\)\s*\(effects\s*\(font\s*\(size 2\.54 2\.54\)\s*\)\s*\)\s*\)\n', '', t)
    assert n == 1
    marks = '\t\t\t(text "ANT"\n\t\t\t\t(at 0 22.86 0)\n\t\t\t\t(effects\n\t\t\t\t\t(font\n\t\t\t\t\t\t(size 1.27 1.27)\n\t\t\t\t\t)\n\t\t\t\t)\n\t\t\t)\n' \
            '\t\t\t(text "USB"\n\t\t\t\t(at 0 -22.86 0)\n\t\t\t\t(effects\n\t\t\t\t\t(font\n\t\t\t\t\t\t(size 1.27 1.27)\n\t\t\t\t\t)\n\t\t\t\t)\n\t\t\t)\n'
    t = t.replace('(symbol "ESP32-DevKitC_0_0"\n', '(symbol "ESP32-DevKitC_0_0"\n' + marks, 1)
    open(path, 'w').write(t)

if __name__ == "__main__":
    main()
