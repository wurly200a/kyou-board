#!/usr/bin/env python3
"""KiCad の SVG を、絵のある範囲に切り詰め、<title> の日時を消す(同じ回路図からは同じバイト列になる。ADR-0017)。

  svg_crop.py <入力.svg> <出力.svg> [余白 mm]   (scripts/tasks/schematic.sh、schematic-check.sh から使う)

KiCad の SVG は座標が絶対値の mm(path の d、rect、circle)。その最小・最大に余白を足して、width・height・viewBox を書き換える。
ページ全体を覆う rect(背景・図面の枠)は範囲の計算から外す。
"""
import re, sys

def main():
    src, dst = sys.argv[1], sys.argv[2]
    margin = float(sys.argv[3]) if len(sys.argv) > 3 else 5.0
    t = open(src).read()
    m = re.search(r'viewBox="([\d.]+) ([\d.]+) ([\d.]+) ([\d.]+)"', t)
    pw, ph = float(m.group(3)), float(m.group(4))
    xs, ys = [], []
    for d in re.findall(r'\sd="([^"]*)"', t):
        nums = [float(n) for n in re.findall(r'-?\d+\.?\d*', d)]
        xs += nums[0::2]; ys += nums[1::2]
    for x, y, w, h in re.findall(r'<rect x="([-\d.]+)" y="([-\d.]+)"\s+width="([\d.]+)" height="([\d.]+)"', t):
        x, y, w, h = map(float, (x, y, w, h))
        if w > pw * 0.9 and h > ph * 0.9:
            continue
        xs += [x, x + w]; ys += [y, y + h]
    for cx, cy, r in re.findall(r'<circle cx="([-\d.]+)" cy="([-\d.]+)" r="([\d.]+)"', t):
        cx, cy, r = map(float, (cx, cy, r)); xs += [cx - r, cx + r]; ys += [cy - r, cy + r]
    x0, y0 = max(0.0, min(xs) - margin), max(0.0, min(ys) - margin)
    x1, y1 = min(pw, max(xs) + margin), min(ph, max(ys) + margin)
    w, h = x1 - x0, y1 - y0
    t = re.sub(r'width="[\d.]+mm" height="[\d.]+mm" viewBox="[^"]*"',
               'width="%.4fmm" height="%.4fmm" viewBox="%.4f %.4f %.4f %.4f"' % (w, h, x0, y0, w, h), t, count=1)
    t = re.sub(r'(<title>SVG Image created as [^<]* date )[^<]*(</title>)', r'\1\2', t)
    open(dst, 'w').write(t)
    print("crop: %.1f x %.1f mm (from %.1f x %.1f), origin (%.1f, %.1f)" % (w, h, pw, ph, x0, y0))

if __name__ == "__main__":
    main()
