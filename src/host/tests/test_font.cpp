#include <gtest/gtest.h>

#include <fstream>
#include <sstream>
#include <string>
#include <vector>

#include "kyou/ui/font.hpp"

namespace {

// UTF-8 を符号位置の並びにする(テスト用。正しい UTF-8 だけを考える)
std::vector<uint32_t> code_points(const std::string& s) {
    std::vector<uint32_t> out;
    for (std::size_t i = 0; i < s.size();) {
        const auto c = static_cast<unsigned char>(s[i]);
        int n = c < 0x80 ? 1 : c < 0xE0 ? 2 : c < 0xF0 ? 3 : 4;
        uint32_t cp = n == 1 ? c : c & (0xFF >> (n + 1));
        for (int k = 1; k < n; k++) cp = (cp << 6) | (static_cast<unsigned char>(s[i + k]) & 0x3F);
        out.push_back(cp);
        i += n;
    }
    return out;
}

bool has_glyph(uint32_t cp) {
    lv_font_glyph_dsc_t dsc{};
    return lv_font_get_glyph_dsc(&kyou_font_12, &dsc, cp, 0);
}

}  // namespace

// REQ-001: 品目名・画面の字を日本語で出す。フォントに、一覧の字と ASCII がすべてある
TEST(Req001_Font, HasEveryListedCharAndAscii) {
    std::ifstream f(KYOU_UI_FONTS_DIR "/kyou_font_12.chars");
    std::stringstream ss;
    ss << f.rdbuf();
    const auto listed = code_points(ss.str());
    ASSERT_GT(listed.size(), 10u);
    for (uint32_t cp : listed) {
        if (cp == '\n') continue;
        EXPECT_TRUE(has_glyph(cp)) << "U+" << std::hex << cp << " がフォントにない(scripts/run.sh font)";
    }
    for (uint32_t cp = 0x20; cp <= 0x7E; cp++) EXPECT_TRUE(has_glyph(cp)) << "ASCII " << cp;
}

TEST(Req001_Font, TwelvePixelOneBit) {
    EXPECT_EQ(lv_font_get_line_height(&kyou_font_12), 14);  // 4 行の配置の前提(docs/results/phase08.md の調査 1)
    lv_font_glyph_dsc_t dsc{};
    ASSERT_TRUE(lv_font_get_glyph_dsc(&kyou_font_12, &dsc, 0x65E5 /* 日 */, 0));
    EXPECT_EQ(dsc.format, LV_FONT_GLYPH_FORMAT_A1);
}
