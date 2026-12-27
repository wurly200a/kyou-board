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
constexpr const char* kEveningPrefix = "明日 ";
constexpr const char* kMorningPrefix = "今日 ";
constexpr const char* kNameSeparator = "・";
constexpr const char* kAndMore = "ほか";
constexpr const char* kDoneNote = "右上で取り消し";

// 時間帯の境目(JST の時。phase08b Step 0 の決めること 2)
constexpr int kEveningFrom = 20;
constexpr int kMorningFrom = 6;
constexpr int kMorningUntil = 9;

// 「済み」・取り消しの対象の日。なければ nullopt(9:00〜20:00)
std::optional<year_month_day> target_day(const JstDateTime& t) {
    const int h = static_cast<int>(t.time.hours().count());
    if (h >= kEveningFrom) return year_month_day{sys_days{t.date} + days{1}};
    if (h < kMorningUntil) return t.date;
    return std::nullopt;
}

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

std::string iso_date(year_month_day d) {
    char buf[16];
    std::snprintf(buf, sizeof buf, "%04d-%02u-%02u", static_cast<int>(d.year()), static_cast<unsigned>(d.month()),
                  static_cast<unsigned>(d.day()));
    return buf;
}

Icon icon_from_name(std::string_view name) {
    if (name == "fire") return Icon::Fire;
    if (name == "bottle") return Icon::Bottle;
    if (name == "bulb") return Icon::Bulb;
    if (name == "branch") return Icon::Branch;
    return Icon::None;
}

// 表示の部分(今日・明日の品目、見出し、次の収集。phase08a)
static View display_view(const collection::ParseResult& rules, std::optional<sys_seconds> now) {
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

View make_view(const collection::ParseResult& rules, std::optional<sys_seconds> now, const DoneState& done) {
    View v = display_view(rules, now);
    if (!now || !v.show_days) return v;
    const auto jst = to_jst(*now);
    v.today.done = done.date == jst.date;
    v.tomorrow.done = done.date == year_month_day{sys_days{jst.date} + days{1}};

    // 取り消せる間だけ、4 行目に取り消し方を出す
    if (const auto target = target_day(jst); target && done.date == *target &&
                                             !collection::items_on(rules.schedule, *target).empty())
        v.note = kDoneNote;
    return v;
}

std::optional<Notice> make_notice(const collection::ParseResult& rules, std::optional<sys_seconds> now,
                                  const DoneState& done) {
    if (!now || !rules.ok()) return std::nullopt;
    const auto jst = to_jst(*now);
    const int h = static_cast<int>(jst.time.hours().count());
    const auto target = target_day(jst);
    if (!target || h < kMorningFrom || done.date == *target) return std::nullopt;
    const DayView day = day_view(rules.schedule, *target);
    if (day.items.empty()) return std::nullopt;
    const std::string prefix = h >= kEveningFrom ? kEveningPrefix : kMorningPrefix;
    std::string names;
    for (const auto& item : day.items) names += (names.empty() ? "" : kNameSeparator) + item.name;
    const std::string shorter = day.items.size() > 1 ? day.items.front().name + kAndMore : names;
    return Notice{NoticeKind::Garbage, prefix + names, prefix + shorter};
}

EnterResult on_enter(const collection::ParseResult& rules, std::optional<sys_seconds> now, DoneState& done) {
    const std::string prefix = "kyou-board reminder: ";
    if (!now) return {false, prefix + "enter ignored (time not synced)"};
    if (!rules.ok()) return {false, prefix + "enter ignored (rules have errors)"};
    const auto target = target_day(to_jst(*now));
    if (!target) return {false, prefix + "enter ignored (outside the hours)"};
    const std::string date = iso_date(*target);
    if (collection::items_on(rules.schedule, *target).empty())
        return {false, prefix + "enter ignored (no collection on " + date + ")"};
    if (done.date == *target) {
        done.date.reset();
        return {true, prefix + "undo " + date};
    }
    done.date = *target;
    return {true, prefix + "done " + date};
}

}  // namespace kyou::reminder
