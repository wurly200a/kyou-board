#include "kyou/saved_state.hpp"

namespace kyou::reminder {

using namespace std::chrono;

namespace {

constexpr std::string_view kPrefix = "v1 done=";

// 10 進の数字だけを読む。数字でない字があれば nullopt
std::optional<int> digits(std::string_view s) {
    int n = 0;
    for (const char c : s) {
        if (c < '0' || c > '9') return std::nullopt;
        n = n * 10 + (c - '0');
    }
    return n;
}

}  // namespace

std::string encode_state(const DoneState& state) {
    std::string s(kPrefix);
    if (!state.date) return s;
    return s + iso_date(*state.date);
}

std::optional<DoneState> decode_state(std::string_view text) {
    if (!text.starts_with(kPrefix)) return std::nullopt;
    const auto date = text.substr(kPrefix.size());
    if (date.empty()) return DoneState{};
    if (date.size() != 10 || date[4] != '-' || date[7] != '-') return std::nullopt;
    const auto y = digits(date.substr(0, 4)), m = digits(date.substr(5, 2)), d = digits(date.substr(8, 2));
    if (!y || !m || !d) return std::nullopt;
    const year_month_day ymd{year{*y}, month{static_cast<unsigned>(*m)}, day{static_cast<unsigned>(*d)}};
    if (!ymd.ok()) return std::nullopt;
    return DoneState{ymd};
}

}  // namespace kyou::reminder
