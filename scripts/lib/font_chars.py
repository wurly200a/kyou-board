# 画面のフォントに入れる字(ASCII 以外)を集める(ADR-0025)。
#   python3 -I scripts/lib/font_chars.py <リポジトリ> <出力の .chars>
# 集める範囲: src/ui/fonts/base.chars、画面とロジックのソースの文字列のリテラルの中の字、ルールのデータの short= の値。
# コメントの字は入れない(コメントは日本語なので、全部入れるとフォントが大きくなる)
import glob
import os
import re
import sys

root, out = sys.argv[1], sys.argv[2]
chars = set()


def add(text):
    chars.update(c for c in text if ord(c) > 0x7E and not c.isspace())


with open(os.path.join(root, "src/ui/fonts/base.chars"), encoding="utf-8") as f:
    add(f.read())

literal = re.compile(r'"((?:[^"\\\n]|\\.)*)"')
sources = glob.glob(os.path.join(root, "src/ui/src/*.cpp")) + glob.glob(os.path.join(root, "src/core/src/reminder*.cpp"))
for path in sorted(sources):
    with open(path, encoding="utf-8") as f:
        text = f.read()
    text = re.sub(r"//[^\n]*", "", text)  # 行のコメント(文字列の中の // は、ここでは考えない)
    for m in literal.finditer(text):
        add(m.group(1))

short = re.compile(r"\bshort=(\S+)")
for path in sorted(glob.glob(os.path.join(root, "src/rules/*.rules"))):
    with open(path, encoding="utf-8") as f:
        for line in f:
            line = line.split("#", 1)[0]
            for m in short.finditer(line):
                add(m.group(1))

with open(out, "w", encoding="utf-8") as f:
    f.write("".join(sorted(chars)) + "\n")
print(f"font chars: {len(chars)} (non-ASCII) -> {out}")
