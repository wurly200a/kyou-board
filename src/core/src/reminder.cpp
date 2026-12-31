#include "kyou/reminder.hpp"

#include <algorithm>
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
constexpr const char* kUnsetMessage = "ゴミの日が未設定";
constexpr const char* kUnsetMore = "－か＋で「ブラウザ";  // 情報の画面(kyou/info_board.hpp)の見出しを案内する
constexpr const char* kUnsetNote = "で設定」を開く";
constexpr const char* kNextTableSuffix = "からの分を設定";
constexpr const char* kNextPrefix = "次の";
constexpr const char* kEveningPrefix = "明日 ";
constexpr const char* kMorningPrefix = "今日 ";
constexpr const char* kNameSeparator = "・";
constexpr const char* kAndMore = "ほか";
constexpr const char* kDoneNote = "右上で取り消し";

int minute_of_day(const JstDateTime& t) { return static_cast<int>(t.time.hours().count() * 60 + t.time.minutes().count()); }

// 「済み」・取り消しの対象の日。なければ nullopt(既定では 9:00〜20:00)
std::optional<year_month_day> target_day(const JstDateTime& t, const Hours& hours) {
    const int m = minute_of_day(t);
    if (m >= hours.evening_from) return year_month_day{sys_days{t.date} + days{1}};
    if (m < hours.morning_until) return t.date;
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

// 今日・明日に出ていない品目のうち、明後日以降で次の収集がいちばん近いもの(同じ日なら品目の順。決めること 1 の (a))。
// 途中で次の年の表に替わるので、日ごとに表を選び、品目は表示名で見分ける
std::string next_note(const collection::Tables& tables, year_month_day today, const View& v) {
    const auto hidden = [&](const std::string& name) { return !shown(v.today, name) && !shown(v.tomorrow, name); };
    const sys_days from = sys_days{today} + days{2}, until = from + days{366};
    // 出ていない品目がなければ、先の日を調べない(刻みごとに呼ばれるため)
    const auto any_hidden = [&](const collection::Schedule& s) {
        return std::any_of(s.items.begin(), s.items.end(), [&](const auto& item) { return hidden(item.short_name); });
    };
    if (!any_hidden(tables.on(from)) && !any_hidden(tables.on(until))) return "";
    for (sys_days d = from; d < until; d += days{1})
        for (const auto& item : day_view(tables.on(d), d).items)
            if (hidden(item.name)) return std::string(kNextPrefix) + item.name + " " + month_day_weekday(d);
    return "";
}

// "4月からの分を設定"。月の途中から始まるなら "4/16からの分を設定"
std::string next_table_note(year_month_day from) {
    const auto m = std::to_string(static_cast<unsigned>(from.month())), d = std::to_string(static_cast<unsigned>(from.day()));
    return (from.day() == day{1} ? m + "月" : m + "/" + d) + kNextTableSuffix;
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
static View display_view(const Settings& settings, std::optional<sys_seconds> now) {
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
    if (settings.state == Settings::State::Error) {
        v.message = kRulesErrorMessage;
        return v;
    }
    if (settings.state == Settings::State::Unset) {
        v.message = kUnsetMessage;
        v.message_more = kUnsetMore;
        v.note = kUnsetNote;
        return v;
    }
    const auto& tables = settings.tables;
    const year_month_day tomorrow{sys_days{jst.date} + days{1}};
    v.show_days = true;
    v.today = day_view(tables.on(jst.date), jst.date);
    v.tomorrow = day_view(tables.on(tomorrow), tomorrow);
    const auto needed = tables.next_needed(jst.date);
    v.note = needed ? next_table_note(*needed) : next_note(tables, jst.date, v);
    return v;
}

View make_view(const Settings& settings, std::optional<sys_seconds> now, const DoneState& done) {
    View v = display_view(settings, now);
    if (!now || !v.show_days) return v;
    const auto jst = to_jst(*now);
    v.today.done = done.date == jst.date;
    v.tomorrow.done = done.date == year_month_day{sys_days{jst.date} + days{1}};

    // 取り消せる間だけ、4 行目に取り消し方を出す
    if (const auto target = target_day(jst, settings.hours); target && done.date == *target &&
                                             !collection::items_on(settings.tables.on(*target), *target).empty())
        v.note = kDoneNote;
    return v;
}

std::optional<Notice> make_notice(const Settings& settings, std::optional<sys_seconds> now,
                                  const DoneState& done) {
    if (!now || settings.state != Settings::State::Ready) return std::nullopt;
    const auto jst = to_jst(*now);
    const auto& hours = settings.hours;
    const auto target = target_day(jst, hours);
    const bool evening = minute_of_day(jst) >= hours.evening_from;
    if (!target || done.date == *target || !(evening ? hours.evening : hours.morning)) return std::nullopt;
    if (!evening && minute_of_day(jst) < hours.morning_from) return std::nullopt;
    const DayView day = day_view(settings.tables.on(*target), *target);
    if (day.items.empty()) return std::nullopt;
    const std::string prefix = evening ? kEveningPrefix : kMorningPrefix;
    std::string names;
    for (const auto& item : day.items) names += (names.empty() ? "" : kNameSeparator) + item.name;
    const std::string shorter = day.items.size() > 1 ? day.items.front().name + kAndMore : names;
    return Notice{NoticeKind::Garbage, prefix + names, prefix + shorter};
}

EnterResult on_enter(const Settings& settings, std::optional<sys_seconds> now, DoneState& done) {
    const std::string prefix = "kyou-board reminder: ";
    if (!now) return {false, prefix + "enter ignored (time not synced)"};
    if (settings.state == Settings::State::Error) return {false, prefix + "enter ignored (rules have errors)"};
    if (settings.state == Settings::State::Unset) return {false, prefix + "enter ignored (no table yet)"};
    const auto target = target_day(to_jst(*now), settings.hours);
    if (!target) return {false, prefix + "enter ignored (outside the hours)"};
    const std::string date = iso_date(*target);
    if (collection::items_on(settings.tables.on(*target), *target).empty())
        return {false, prefix + "enter ignored (no collection on " + date + ")"};
    if (done.date == *target) {
        done.date.reset();
        return {true, prefix + "undo " + date};
    }
    done.date = *target;
    return {true, prefix + "done " + date};
}

}  // namespace kyou::reminder
