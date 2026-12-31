#include "kyou/area_table.hpp"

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

    out.days = list_days(s);
    unsigned seen = 0;
    for (const auto& d : out.days) seen |= d.items;
    for (std::size_t i = 0; i < s.items.size(); i++)
        if (!(seen >> i & 1)) out.warnings.push_back({Warning::Kind::NoCollection, s.items[i].code, std::nullopt});
    for (const auto& e : s.exceptions)
        if (e.date < s.period->from || e.date > s.period->until) out.warnings.push_back({Warning::Kind::OutsidePeriod, "", e.date});
    return out;
}

std::vector<ListedDay> list_days(const Schedule& schedule) {
    std::vector<ListedDay> out;
    if (!schedule.period) return out;
    Schedule usual = schedule;
    usual.exceptions.clear();
    const auto bits = [](Date date, const Schedule& s) {
        std::uint16_t out = 0;
        for (const auto& code : items_on(s, date))
            for (std::size_t i = 0; i < s.items.size(); i++)
                if (s.items[i].code == code) out |= std::uint16_t(1u << i);
        return out;
    };
    for (sys_days d{schedule.period->from}; d <= sys_days{schedule.period->until}; d += days{1}) {
        const auto items = bits(d, schedule);
        const bool changed = items != bits(d, usual);
        if (changed || items) out.push_back({d, items, changed});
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
