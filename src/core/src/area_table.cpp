#include "kyou/area_table.hpp"

#include <algorithm>

namespace kyou::collection {

using std::chrono::days;
using std::chrono::sys_days;

TableCheck check_table(std::string_view text) {
    TableCheck out;
    if (text.size() > kMaxTableBytes) {
        out.errors.push_back({0, "too large: " + std::to_string(text.size()) + " bytes (up to " + std::to_string(kMaxTableBytes) + ")"});
        return out;
    }
    auto parsed = parse_schedule(text);
    out.schedule = std::move(parsed.schedule);
    out.errors = std::move(parsed.errors);
    const auto& s = out.schedule;
    if (s.items.size() > kMaxItems) out.errors.push_back({0, "too many items (up to " + std::to_string(kMaxItems) + ")"});
    if (!out.errors.empty()) return out;  // 読めなかった行の続きの誤りは出さない
    if (s.items.empty()) out.errors.push_back({0, "no items"});
    if (!s.period)
        out.errors.push_back({0, "no period"});
    else if ((sys_days{s.period->until} - sys_days{s.period->from}).count() >= kMaxPeriodDays)
        out.errors.push_back({0, "the period is too long (up to " + std::to_string(kMaxPeriodDays) + " days)"});
    if (!out.errors.empty()) return out;

    const auto listed = list_days(s);
    for (const auto& item : s.items) {
        const bool any = std::any_of(listed.begin(), listed.end(), [&](const ListedDay& d) {
            return std::find(d.items.begin(), d.items.end(), item.code) != d.items.end();
        });
        if (!any) out.warnings.push_back({Warning::Kind::NoCollection, item.code, std::nullopt});
    }
    for (const auto& e : s.exceptions)
        if (e.date < s.period->from || e.date > s.period->until) out.warnings.push_back({Warning::Kind::OutsidePeriod, "", e.date});
    return out;
}

std::vector<ListedDay> list_days(const Schedule& schedule) {
    std::vector<ListedDay> out;
    if (!schedule.period) return out;
    Schedule usual = schedule;
    usual.exceptions.clear();
    for (sys_days d{schedule.period->from}; d <= sys_days{schedule.period->until}; d += days{1}) {
        auto items = items_on(schedule, d);
        const bool changed = items != items_on(usual, d);
        if (changed || !items.empty()) out.push_back({d, std::move(items), changed});
    }
    return out;
}

Tables::Tables(Schedule current, std::optional<Schedule> next) : current_(std::move(current)), next_(std::move(next)) {}

bool Tables::moved_to_next(Date today) const { return next_ && next_->period && today >= next_->period->from; }

const Schedule& Tables::on(Date date) const { return moved_to_next(date) ? *next_ : current_; }

std::optional<Date> Tables::next_needed(Date today) const {
    const auto& s = on(today);
    if ((next_ && !moved_to_next(today)) || !s.period) return std::nullopt;
    if (sys_days{today} + days{kRemindDays} <= sys_days{s.period->until}) return std::nullopt;
    return Date{sys_days{s.period->until} + days{1}};
}

}  // namespace kyou::collection
