#include "kyou/collection.hpp"

#include <algorithm>

namespace kyou::collection {

using std::chrono::days;
using std::chrono::sys_days;
using std::chrono::weekday;

namespace {

bool has(const std::vector<std::string>& v, std::string_view s) { return std::find(v.begin(), v.end(), s) != v.end(); }

struct Matcher {
    sys_days day;
    weekday wd;
    unsigned dom;

    bool operator()(const Weekly& r) const { return (r.weekdays & weekday_bit(wd)) != 0; }
    bool operator()(const NthWeekday& r) const {
        const unsigned nth = (dom - 1) / 7 + 1;
        return (r.weekdays & weekday_bit(wd)) != 0 && (r.nths & (1u << nth)) != 0;
    }
    bool operator()(const EveryNWeeks& r) const {
        if (r.weeks <= 0 || !r.anchor.ok()) return false;
        const long period = 7L * r.weeks;
        const long diff = (day - sys_days{r.anchor}).count();
        return ((diff % period) + period) % period == 0;
    }
};

}  // namespace

bool matches(const Rule& rule, Date date) {
    if (!date.ok()) return false;
    const sys_days day{date};
    return std::visit(Matcher{day, weekday{day}, static_cast<unsigned>(date.day())}, rule);
}

bool matches(const ItemRule& r, Date date) {
    if (r.months != 0 && (r.months & (1u << static_cast<unsigned>(date.month()))) == 0) return false;
    if ((r.from && date < *r.from) || (r.until && date > *r.until)) return false;
    return matches(r.rule, date);
}

std::vector<std::string> items_on(const Schedule& schedule, Date date) {
    std::vector<std::string> out;
    for (const auto& item : schedule.items) {
        bool on = std::any_of(schedule.rules.begin(), schedule.rules.end(), [&](const ItemRule& r) {
            return r.item == item.code && matches(r, date);
        });
        for (const auto& e : schedule.exceptions) {
            if (e.date != date) continue;
            if (e.kind == Exception::Kind::Skip && (e.items.empty() || has(e.items, item.code))) on = false;
        }
        for (const auto& e : schedule.exceptions) {
            if (e.date == date && e.kind == Exception::Kind::Add && has(e.items, item.code)) on = true;
        }
        if (on) out.push_back(item.code);
    }
    return out;
}

std::optional<Date> next_collection(const Schedule& schedule, std::string_view item, Date from, int max_days) {
    if (!from.ok()) return std::nullopt;
    for (int i = 0; i < max_days; i++) {
        const Date d{sys_days{from} + days{i}};
        if (has(items_on(schedule, d), item)) return d;
    }
    return std::nullopt;
}

}  // namespace kyou::collection
