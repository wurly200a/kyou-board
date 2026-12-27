#include "kyou/ui/font.hpp"

#include <cstdint>

namespace kyou::ui {

namespace {

constexpr const char* kMissing = "〓";

bool has_glyph(uint32_t cp) {
    lv_font_glyph_dsc_t dsc;
    return lv_font_get_glyph_dsc(&kyou_font_12, &dsc, cp, 0);
}

// s[i] から 1 字を読む。正しい UTF-8 でなければ長さ 0
struct Char {
    uint32_t cp;
    std::size_t len;
};
Char decode(const std::string& s, std::size_t i) {
    const auto c = static_cast<unsigned char>(s[i]);
    const std::size_t n = c < 0x80 ? 1 : c >= 0xC2 && c < 0xE0 ? 2 : c >= 0xE0 && c < 0xF0 ? 3 : c >= 0xF0 && c < 0xF5 ? 4 : 0;
    if (n == 0 || i + n > s.size()) return {0, 0};
    uint32_t cp = n == 1 ? c : c & (0xFF >> (n + 1));
    for (std::size_t k = 1; k < n; k++) {
        const auto b = static_cast<unsigned char>(s[i + k]);
        if ((b & 0xC0) != 0x80) return {0, 0};
        cp = (cp << 6) | (b & 0x3F);
    }
    return {cp, n};
}

}  // namespace

std::string displayable(const std::string& text) {
    std::string out;
    for (std::size_t i = 0; i < text.size();) {
        const auto [cp, len] = decode(text, i);
        if (len == 0) {  // 壊れたバイトの続きは、まとめて 1 字にする
            out += kMissing;
            do i++;
            while (i < text.size() && (static_cast<unsigned char>(text[i]) & 0xC0) == 0x80);
            continue;
        }
        // 字形の選択子(異体字を選ぶ見えない符号)は捨てる
        const bool selector = (cp >= 0xFE00 && cp <= 0xFE0F) || (cp >= 0xE0100 && cp <= 0xE01EF);
        if (cp == 0x2016) out += "∥";  // JIS の同じ字の、別の符号(scripts/lib/font_chars.py の SAME_SHAPE)
        else if (cp == 0x2212) out += "－";
        else if (cp == 0x301C) out += "～";
        else if (!selector) out += has_glyph(cp) ? text.substr(i, len) : kMissing;
        i += len;
    }
    return out;
}

}  // namespace kyou::ui
