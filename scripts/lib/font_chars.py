# 画面のフォントに入れる字(ASCII 以外)の一覧を作る(ADR-0033)。
#   python3 -I scripts/lib/font_chars.py <出力の .chars>
# JIS X 0208 の全部(記号・かな・第 1 水準・第 2 水準の漢字)。元のフォント(PixelMplus)にない 3 字は、同じ形の全角の字に替える
import sys

SAME_SHAPE = {"\u2016": "\u2225", "\u2212": "\uff0d", "\u301c": "\uff5e"}  # ‖ − 〜(画面に出すときの置き換えは src/ui/src/text.cpp)

chars = set()
for row in range(1, 85):
    for cell in range(1, 95):
        try:
            c = bytes([0xA0 + row, 0xA0 + cell]).decode("euc_jp")
        except UnicodeDecodeError:
            continue
        if not c.isspace():
            chars.add(SAME_SHAPE.get(c, c))

with open(sys.argv[1], "w", encoding="utf-8") as f:
    f.write("".join(sorted(chars)) + "\n")
print(f"font chars: {len(chars)} (non-ASCII) -> {sys.argv[1]}")
