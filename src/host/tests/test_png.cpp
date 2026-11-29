#include <gtest/gtest.h>

#include <cstdint>
#include <vector>

#include "png.hpp"

using kyou::ui::Frame;
using kyou::ui::kHeight;
using kyou::ui::kWidth;

namespace {
uint32_t be32(const std::vector<uint8_t>& b, std::size_t at) {
    return (uint32_t(b[at]) << 24) | (uint32_t(b[at + 1]) << 16) | (uint32_t(b[at + 2]) << 8) | b[at + 3];
}

// 無圧縮ブロックだけの zlib を展開する(テスト用)
std::vector<uint8_t> inflate_stored(const std::vector<uint8_t>& z) {
    std::vector<uint8_t> out;
    std::size_t p = 2;
    for (bool last = false; !last;) {
        last = z[p] & 1;
        EXPECT_EQ(z[p] >> 1, 0) << "無圧縮ブロックのはず";
        const std::size_t n = z[p + 1] | (z[p + 2] << 8);
        p += 5;
        out.insert(out.end(), z.begin() + p, z.begin() + p + n);
        p += n;
    }
    return out;
}
}  // namespace

// REQ-111: LVGL の画面(1bit のフレーム)を PNG に出力できる
TEST(Req111_Png, HeaderAndPixels) {
    Frame f;
    f.bits[0] = 0x80;                                 // (0,0) を点灯
    f.bits[(kHeight - 1) * kWidth / 8 + 15] = 0x01;   // (127,63) を点灯
    const int scale = 2;
    const auto png = kyou::host::encode_png(f, scale);

    const std::vector<uint8_t> sig = {0x89, 'P', 'N', 'G', '\r', '\n', 0x1a, '\n'};
    ASSERT_TRUE(std::equal(sig.begin(), sig.end(), png.begin()));
    EXPECT_EQ(be32(png, 8), 13u);  // IHDR の長さ
    EXPECT_EQ(std::string(png.begin() + 12, png.begin() + 16), "IHDR");
    EXPECT_EQ(be32(png, 16), uint32_t(kWidth * scale));
    EXPECT_EQ(be32(png, 20), uint32_t(kHeight * scale));
    EXPECT_EQ(png[24], 1);  // 1bit
    EXPECT_EQ(png[25], 0);  // グレースケール

    const std::size_t idat = 8 + 25;
    ASSERT_EQ(std::string(png.begin() + idat + 4, png.begin() + idat + 8), "IDAT");
    const std::vector<uint8_t> z(png.begin() + idat + 8, png.begin() + idat + 8 + be32(png, idat));
    const auto raw = inflate_stored(z);
    const int stride = kWidth * scale / 8;
    ASSERT_EQ(raw.size(), std::size_t(kHeight * scale * (stride + 1)));
    // 左上の 2x2 が点灯、その右は消灯
    EXPECT_EQ(raw[0], 0);           // フィルタなし
    EXPECT_EQ(raw[1], 0xC0);
    EXPECT_EQ(raw[1 + stride + 1], 0xC0);
    // 右下の 2x2 が点灯
    const std::size_t last_row = std::size_t(kHeight * scale - 1) * (stride + 1);
    EXPECT_EQ(raw[last_row + stride], 0x03);
}

// REQ-111: 同じフレームからは同じバイト列
TEST(Req111_Png, Deterministic) {
    Frame f;
    f.bits[10] = 0x5a;
    EXPECT_EQ(kyou::host::encode_png(f, 4), kyou::host::encode_png(f, 4));
}
