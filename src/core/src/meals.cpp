#include "kyou/meals.hpp"

#include <algorithm>
#include <charconv>

#include "cJSON.h"
#include "kyou/reminder.hpp"

namespace kyou::meals {

using namespace std::chrono;

namespace {

int int_of(const cJSON* object, const char* key) {
    const cJSON* v = cJSON_GetObjectItemCaseSensitive(object, key);
    return cJSON_IsNumber(v) ? v->valueint : 0;
}

Meal to_meal(int v) { return v >= 1 && v <= 3 ? static_cast<Meal>(v) : Meal::Unknown; }

// 0 は「その日の指定なし」で、既定を使う。知らない値は既定に倒さず Unknown にする
Meal effective(int value, int fallback) { return to_meal(value == 0 ? fallback : value); }

year_month_day plus_days(year_month_day d, int n) { return year_month_day{sys_days{d} + days{n}}; }

Meal& cell(DayMeals& d, bool dinner) { return dinner ? d.dinner : d.lunch; }
Meal cell(const DayMeals& d, bool dinner) { return dinner ? d.dinner : d.lunch; }

template <class T>
T* find_id(std::vector<T>& v, int id) {
    const auto it = std::find_if(v.begin(), v.end(), [id](const T& p) { return p.id == id; });
    return it == v.end() ? nullptr : &*it;
}

// 全部が数字の並びを読む
std::optional<int> number(std::string_view s) {
    int n = 0;
    const auto [end, ec] = std::from_chars(s.data(), s.data() + s.size(), n);
    if (s.empty() || s[0] == '-' || ec != std::errc{} || end != s.data() + s.size()) return std::nullopt;
    return n;
}

}  // namespace

std::optional<Plan> parse_plan(std::string_view json, year_month_day first) {
    cJSON* root = cJSON_ParseWithLength(json.data(), json.size());
    Plan plan{first, {}};
    bool has_first = false;
    for (int d = 0; d < kDays; d++) {
        const cJSON* list = cJSON_GetObjectItemCaseSensitive(root, reminder::iso_date(plus_days(first, d)).c_str());
        if (!cJSON_IsArray(list)) continue;
        if (d == 0) has_first = true;
        const cJSON* item = nullptr;
        cJSON_ArrayForEach(item, list) {
            const int id = int_of(item, "user_id");
            if (id <= 0) continue;
            Person* p = find_id(plan.people, id);
            if (!p) {
                if (plan.people.size() >= kMaxPeople) continue;
                const cJSON* name = cJSON_GetObjectItemCaseSensitive(item, "user_name");
                plan.people.push_back({id, cJSON_IsString(name) ? name->valuestring : "", {}});
                p = &plan.people.back();
            }
            p->days[d] = {effective(int_of(item, "lunch"), int_of(item, "defaultLunch")),
                          effective(int_of(item, "dinner"), int_of(item, "defaultDinner"))};
        }
    }
    cJSON_Delete(root);
    if (!has_first) return std::nullopt;
    return plan;
}

std::optional<Plan> starting_at(const Plan& plan, year_month_day today) {
    const auto offset = (sys_days{today} - sys_days{plan.first}).count();
    if (offset < 0 || offset >= kDays) return std::nullopt;
    Plan out{today, plan.people};
    for (auto& p : out.people)
        for (int d = 0; d < kDays; d++) p.days[d] = d + offset < kDays ? p.days[d + offset] : DayMeals{};
    return out;
}

Review review(const std::optional<Confirmed>& before, const Plan& plan, const JstDateTime& now) {
    Review r{{plan.first, {}}, {}};
    // 前の確認を、今日から始まる形にずらす。2 日以上離れていれば、比べるものがない
    const auto offset = before ? (sys_days{plan.first} - sys_days{before->first}).count() : -1;
    for (const auto& p : plan.people) {
        Confirmed::Entry e{p.id, {}};
        if (before)
            for (const auto& old : before->people)
                if (old.id == p.id)
                    for (int d = 0; d < 2; d++)
                        if (offset >= 0 && d + offset < 2) e.days[d] = old.days[d + offset];
        r.confirmed.people.push_back(e);
    }
    const auto hour = now.time.hours().count();
    for (int d = 0; d < 2; d++)
        for (const bool dinner : {false, true}) {
            const bool passed = d == 0 && hour >= (dinner ? kDinnerPassedHour : kLunchPassedHour);
            for (std::size_t i = 0; i < plan.people.size(); i++) {
                Meal& known = cell(r.confirmed.people[i].days[d], dinner);
                const Meal current = cell(plan.people[i].days[d], dinner);
                if (current == Meal::Unknown || current == known) continue;
                if (known == Meal::Unknown || passed) known = current;
                else r.changes.push_back({plan.people[i].id, plan.people[i].name, d, dinner, known, current});
            }
        }
    return r;
}

void confirm(Confirmed& confirmed, const std::vector<Change>& changes) {
    for (const auto& c : changes)
        if (auto* e = find_id(confirmed.people, c.id); e && (c.day == 0 || c.day == 1)) cell(e->days[c.day], c.dinner) = c.to;
}

std::string encode_confirmed(const Confirmed& confirmed) {
    std::string s = "v1 " + reminder::iso_date(confirmed.first);
    for (const auto& e : confirmed.people) {
        s += " " + std::to_string(e.id) + ":";
        for (const auto& d : e.days)
            for (const Meal m : {d.lunch, d.dinner}) s += static_cast<char>('0' + static_cast<int>(m));
    }
    return s;
}

std::optional<Confirmed> decode_confirmed(std::string_view text) {
    if (!text.starts_with("v1 ")) return std::nullopt;
    text.remove_prefix(3);
    if (text.size() < 10 || text[4] != '-' || text[7] != '-') return std::nullopt;
    const auto y = number(text.substr(0, 4)), m = number(text.substr(5, 2)), d = number(text.substr(8, 2));
    if (!y || !m || !d) return std::nullopt;
    Confirmed c{year_month_day{year{*y}, month{static_cast<unsigned>(*m)}, day{static_cast<unsigned>(*d)}}, {}};
    if (!c.first.ok()) return std::nullopt;
    text.remove_prefix(10);
    while (!text.empty()) {
        if (text[0] != ' ') return std::nullopt;
        text.remove_prefix(1);
        const auto entry = text.substr(0, text.find(' '));
        const auto colon = entry.find(':');
        if (colon == std::string_view::npos || entry.size() != colon + 5) return std::nullopt;
        const auto id = number(entry.substr(0, colon));
        if (!id) return std::nullopt;
        Confirmed::Entry e{*id, {}};
        for (int i = 0; i < 4; i++) {
            const char ch = entry[colon + 1 + i];
            if (ch < '0' || ch > '3') return std::nullopt;
            cell(e.days[i / 2], i % 2 == 1) = static_cast<Meal>(ch - '0');
        }
        c.people.push_back(e);
        text.remove_prefix(entry.size());
    }
    return c;
}

}  // namespace kyou::meals
