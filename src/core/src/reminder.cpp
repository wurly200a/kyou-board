#include "kyou/reminder.hpp"

#include <cstdio>

#include "kyou/clock.hpp"

namespace kyou::reminder {

using namespace std::chrono;

namespace {

// 画面に出す決まった文(フォントの字は scripts/lib/font_chars.py がここの文字列のリテラルから集める)
constexpr const char* kWeekdays[] = {"日", "月", "火", "水", "木", "金", "土"};
constexpr const char* kUnsyncedHeader = "--/--(-) --:--";
constexpr const char* kUnsyncedMessage = "時刻を合わせています";
constexpr const char* kUnsyncedNote = "Wi-Fi を確かめて";
constexpr const char* kRulesErrorMessage = "ルールに誤り";
constexpr const char* kNextPrefix = "次の";

std::string month_day_weekday(year_month_day d) {
    char buf[32];
    std::snprintf(buf, sizeof buf, "%u/%u(%s)", static_cast<unsigned>(d.month()), static_cast<unsigned>(d.day()),
                  kWeekdays[weekday{sys_days{d}}.c_encoding()]);
    return buf;
}

DayView day_view(const collection::Schedule& s, year_month_day d) {
    DayView v;
    for (const auto& code : collection::items_on(s, d))
        for (const auto& item : s.items)
            if (item.code == code) v.items.push_back({item.short_name, icon_from_name(item.icon)});
    return v;
}

bool shown(const DayView& v, const std::string& name) {
    for (const auto& i : v.items)
        if (i.name == name) return true;
    return false;
}

// 今日・明日に出ていない品目のうち、明後日以降で次の収集がいちばん近いもの(同じ日なら品目の順。決めること 1 の (a))
std::string next_note(const collection::Schedule& s, year_month_day today, const View& v) {
    const year_month_day from{sys_days{today} + days{2}};
    const collection::Item* best = nullptr;
    std::optional<year_month_day> best_date;
    for (const auto& item : s.items) {
        if (shown(v.today, item.short_name) || shown(v.tomorrow, item.short_name)) continue;
        const auto d = collection::next_collection(s, item.code, from);
        if (d && (!best_date || sys_days{*d} < sys_days{*best_date})) {
            best = &item;
            best_date = d;
        }
    }
    if (!best) return "";
    return std::string(kNextPrefix) + best->short_name + " " + month_day_weekday(*best_date);
}

}  // namespace

Icon icon_from_name(std::string_view name) {
    if (name == "fire") return Icon::Fire;
    if (name == "bottle") return Icon::Bottle;
    if (name == "bulb") return Icon::Bulb;
    if (name == "branch") return Icon::Branch;
    return Icon::None;
}

View make_view(const collection::ParseResult& rules, std::optional<sys_seconds> now) {
    View v;
    if (!now) {
        v.header = kUnsyncedHeader;
        v.message = kUnsyncedMessage;
        v.note = kUnsyncedNote;
        return v;
    }
    const auto jst = to_jst(*now);
    char hm[8];
    std::snprintf(hm, sizeof hm, "%02ld:%02ld", static_cast<long>(jst.time.hours().count()),
                  static_cast<long>(jst.time.minutes().count()));
    v.header = month_day_weekday(jst.date) + " " + hm;
    if (!rules.ok()) {
        v.message = kRulesErrorMessage;
        return v;
    }
    v.show_days = true;
    v.today = day_view(rules.schedule, jst.date);
    v.tomorrow = day_view(rules.schedule, year_month_day{sys_days{jst.date} + days{1}});
    v.note = next_note(rules.schedule, jst.date, v);
    return v;
}

}  // namespace kyou::reminder
