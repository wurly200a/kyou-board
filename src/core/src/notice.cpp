#include "kyou/notice.hpp"

namespace kyou {

int text_width(const std::string& utf8) {
    int w = 0;
    for (const char c : utf8) {
        const auto b = static_cast<unsigned char>(c);
        if (b < 0x80) w += 6;
        else if (b >= 0xC0) w += 12;  // 続きのバイト(0x80〜0xBF)は数えない
    }
    return w;
}

std::optional<Band> make_band(const std::vector<Notice>& sorted) {
    if (sorted.empty()) return std::nullopt;
    Band band;
    int room = kBandWidth;
    if (sorted.size() > 1) {
        band.more = "+" + std::to_string(sorted.size() - 1);
        room -= text_width(band.more) + 6;  // 文との間を半角 1 つ空ける
    }
    const Notice& first = sorted.front();
    band.text = text_width(first.text) <= room ? first.text : first.short_text;
    return band;
}

}  // namespace kyou
