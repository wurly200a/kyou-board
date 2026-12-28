"""QEMU の screendump(PPM)と、ホストの画面スナップショット(1bit の PNG)を画素単位で比べる(phase03 Step 4)。

    python3 -I scripts/lib/screen_compare.py <screendump.ppm> <snapshot.png> <out.png>

out.png に screendump を PNG にしたものを書く(証拠用)。一致すれば 0、違えば 1 を返す。
<snapshot.png> の代わりに black と書くと、真っ黒(画面が消えている)かを見る(phase11c)。
PNG は kyou-snapshot が書く形(1bit グレースケール、フィルタなし)だけを読む。
"""
import struct
import sys
import zlib


def read_ppm(path):
    data = open(path, "rb").read()
    parts = data.split(b"\n", 3)  # P6 / "w h" / 255 / 画素
    assert parts[0] == b"P6", "PPM(P6)ではない"
    w, h = map(int, parts[1].split())
    px = parts[3]
    lit = [[px[(y * w + x) * 3] > 127 for x in range(w)] for y in range(h)]
    return w, h, lit, px


def read_png_1bit(path):
    data = open(path, "rb").read()
    pos, idat, w, h = 8, b"", 0, 0
    while pos < len(data):
        n, typ = struct.unpack(">I4s", data[pos:pos + 8])
        body = data[pos + 8:pos + 8 + n]
        if typ == b"IHDR":
            w, h, depth, color = struct.unpack(">IIBB", body[:10])
            assert (depth, color) == (1, 0), "1bit グレースケールではない"
        elif typ == b"IDAT":
            idat += body
        pos += 12 + n
    raw, stride = zlib.decompress(idat), (w + 7) // 8
    lit = []
    for y in range(h):
        row = raw[y * (stride + 1):(y + 1) * (stride + 1)]
        assert row[0] == 0, "フィルタなしのはず"
        lit.append([(row[1 + x // 8] >> (7 - x % 8)) & 1 == 1 for x in range(w)])
    return w, h, lit


def write_png_rgb(path, w, h, px):
    raw = b"".join(b"\0" + px[y * w * 3:(y + 1) * w * 3] for y in range(h))
    def chunk(t, b):
        return struct.pack(">I", len(b)) + t + b + struct.pack(">I", zlib.crc32(t + b))
    open(path, "wb").write(b"\x89PNG\r\n\x1a\n" + chunk(b"IHDR", struct.pack(">IIBBBBB", w, h, 8, 2, 0, 0, 0))
                           + chunk(b"IDAT", zlib.compress(raw)) + chunk(b"IEND", b""))


def main():
    dump, snap, out = sys.argv[1:4]
    dw, dh, dlit, px = read_ppm(dump)
    write_png_rgb(out, dw, dh, px)
    sw, sh, slit = (dw, dh, [[False] * dw] * dh) if snap == "black" else read_png_1bit(snap)
    if (dw, dh) != (sw, sh):
        print(f"screen-compare: size differs: qemu {dw}x{dh}, host {sw}x{sh}")
        return 1
    diff = sum(dlit[y][x] != slit[y][x] for y in range(dh) for x in range(dw))
    lit = sum(map(sum, dlit))
    print(f"screen-compare: {dw}x{dh}, lit {lit}, differing pixels {diff}")
    return 0 if diff == 0 else 1


if __name__ == "__main__":
    sys.exit(main())
