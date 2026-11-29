#include "png.hpp"

#include <array>
#include <cstdio>

namespace kyou::host {
namespace {

uint32_t crc32(const uint8_t* p, std::size_t n, uint32_t c = 0) {
    static const auto table = [] {
        std::array<uint32_t, 256> t{};
        for (uint32_t i = 0; i < 256; i++) {
            uint32_t v = i;
            for (int k = 0; k < 8; k++) v = (v & 1) ? 0xedb88320u ^ (v >> 1) : v >> 1;
            t[i] = v;
        }
        return t;
    }();
    c ^= 0xffffffffu;
    for (std::size_t i = 0; i < n; i++) c = table[(c ^ p[i]) & 0xff] ^ (c >> 8);
    return c ^ 0xffffffffu;
}

void put32(std::vector<uint8_t>& out, uint32_t v) {
    for (int s = 24; s >= 0; s -= 8) out.push_back(static_cast<uint8_t>(v >> s));
}

void chunk(std::vector<uint8_t>& out, const char* type, const std::vector<uint8_t>& data) {
    put32(out, static_cast<uint32_t>(data.size()));
    const std::size_t start = out.size();
    out.insert(out.end(), type, type + 4);
    out.insert(out.end(), data.begin(), data.end());
    put32(out, crc32(out.data() + start, out.size() - start));
}

}  // namespace

std::vector<uint8_t> encode_png(const ui::Frame& frame, int scale) {
    const int w = ui::kWidth * scale, h = ui::kHeight * scale, stride = (w + 7) / 8;

    // 画像の行: 先頭 1 バイトはフィルタ(0 = なし)
    std::vector<uint8_t> raw(static_cast<std::size_t>(h) * (stride + 1), 0);
    for (int y = 0; y < h; y++) {
        uint8_t* row = &raw[static_cast<std::size_t>(y) * (stride + 1) + 1];
        for (int x = 0; x < w; x++)
            if (frame.lit(x / scale, y / scale)) row[x / 8] |= 0x80 >> (x % 8);
    }

    // zlib: ヘッダ、無圧縮ブロック(最大 65535 バイトずつ)、Adler-32
    std::vector<uint8_t> z = {0x78, 0x01};
    for (std::size_t off = 0; off < raw.size(); off += 65535) {
        const std::size_t n = std::min<std::size_t>(65535, raw.size() - off);
        z.push_back(off + n == raw.size() ? 1 : 0);
        z.push_back(n & 0xff);
        z.push_back((n >> 8) & 0xff);
        z.push_back(~n & 0xff);
        z.push_back((~n >> 8) & 0xff);
        z.insert(z.end(), raw.begin() + off, raw.begin() + off + n);
    }
    uint32_t a = 1, b = 0;
    for (uint8_t v : raw) {
        a = (a + v) % 65521;
        b = (b + a) % 65521;
    }
    put32(z, (b << 16) | a);

    std::vector<uint8_t> out = {0x89, 'P', 'N', 'G', '\r', '\n', 0x1a, '\n'};
    std::vector<uint8_t> ihdr;
    put32(ihdr, w);
    put32(ihdr, h);
    ihdr.insert(ihdr.end(), {1, 0, 0, 0, 0});  // 1bit、グレースケール、圧縮 0、フィルタ 0、インターレースなし
    chunk(out, "IHDR", ihdr);
    chunk(out, "IDAT", z);
    chunk(out, "IEND", {});
    return out;
}

bool write_file(const std::string& path, const std::vector<uint8_t>& bytes) {
    std::FILE* f = std::fopen(path.c_str(), "wb");
    if (!f) return false;
    const bool ok = std::fwrite(bytes.data(), 1, bytes.size(), f) == bytes.size();
    return std::fclose(f) == 0 && ok;
}

}  // namespace kyou::host
