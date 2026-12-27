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

// REQ-016: 第 1・第 2 水準の漢字がある(一覧そのものが小さくなっていないか)
TEST(Req016_Font, HasBothKanjiLevels) {
    for (const char* s : {"亜", "腕", "弌", "熙", "〓", "鷗", "→", "～"}) {
        const uint32_t cp = code_points(s)[0];
        EXPECT_EQ(has_glyph(cp), std::string(s) != "鷗") << s;  // 「鷗」は JIS X 0208 にない(「鴎」がある)
    }
}

// REQ-016: ない字と壊れた UTF-8 は「〓」になり、ほかの字はそのまま
TEST(Req016_Text, ReplacesWhatTheFontCannotShow) {
    using kyou::ui::displayable;
    EXPECT_EQ(displayable("太郎 A・熙"), "太郎 A・熙");
    EXPECT_EQ(displayable("髙橋😀"), "〓橋〓");
    EXPECT_EQ(displayable("10〜12"), "10～12");
    EXPECT_EQ(displayable("葛\U000E0100西"), "葛西");      // 異体字の選択子
    EXPECT_EQ(displayable("父\xE6\xAF"), "父〓");           // 途中で切れた字
    EXPECT_EQ(displayable("\x80\x80" "a\xFF" "b"), "〓a〓b");
    EXPECT_EQ(displayable("\xC0\xAF"), "〓");             // 長すぎる符号
    EXPECT_EQ(displayable(""), "");
}

TEST(Req001_Font, TwelvePixelOneBit) {
    EXPECT_EQ(lv_font_get_line_height(&kyou_font_12), 14);  // 4 行の配置の前提(docs/results/phase08.md の調査 1)
    lv_font_glyph_dsc_t dsc{};
    ASSERT_TRUE(lv_font_get_glyph_dsc(&kyou_font_12, &dsc, 0x65E5 /* 日 */, 0));
    EXPECT_EQ(dsc.format, LV_FONT_GLYPH_FORMAT_A1);
}
