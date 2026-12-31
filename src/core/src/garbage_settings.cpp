#include "kyou/garbage_settings.hpp"

#include <cstdio>

namespace kyou::reminder {

namespace {

constexpr std::string_view kTablePrefix = "v1\n";
constexpr int kStep = 30;

// 先頭の "HH:MM" を読んで取り除く。形が違えば -1
int take_time(std::string_view& s) {
    const auto digit = [&](std::size_t i) { return s[i] >= '0' && s[i] <= '9'; };
    if (s.size() < 5 || !digit(0) || !digit(1) || s[2] != ':' || !digit(3) || !digit(4)) return -1;
    const int h = (s[0] - '0') * 10 + (s[1] - '0'), m = (s[3] - '0') * 10 + (s[4] - '0');
    s.remove_prefix(5);
    return m < 60 ? h * 60 + m : -1;
}

bool take(std::string_view& s, std::string_view word) {
    if (!s.starts_with(word)) return false;
    s.remove_prefix(word.size());
    return true;
}

Settings::State state_of(const collection::ParseResult& table) {
    if (!table.ok()) return Settings::State::Error;
    return table.schedule.items.empty() ? Settings::State::Unset : Settings::State::Ready;
}

// 保存した表を読む。知らない版は、行のない誤りにする
collection::ParseResult parse_saved(std::string_view text) {
    if (const auto rules = decode_table(text)) return collection::parse_schedule(*rules);
    return {{}, {{0, "unknown version of the saved table"}}};
}

}  // namespace

bool valid(const Hours& h) {
    for (const int t : {h.evening_from, h.morning_from, h.morning_until})
        if (t % kStep != 0) return false;
    return h.evening_from >= 17 * 60 && h.evening_from <= 23 * 60 + 30 && h.morning_from >= 4 * 60 &&
           h.morning_from < h.morning_until && h.morning_until <= 12 * 60;
}

std::string encode_hours(const Hours& h) {
    char buf[64];
    std::snprintf(buf, sizeof buf, "v1 evening=%02d:%02d morning=%02d:%02d-%02d:%02d", h.evening_from / 60, h.evening_from % 60,
                  h.morning_from / 60, h.morning_from % 60, h.morning_until / 60, h.morning_until % 60);
    return std::string(buf) + (h.evening ? "" : " evening-off") + (h.morning ? "" : " morning-off");
}

std::optional<Hours> decode_hours(std::string_view s) {
    Hours h;
    if (!take(s, "v1 evening=")) return std::nullopt;
    h.evening_from = take_time(s);
    if (!take(s, " morning=")) return std::nullopt;
    h.morning_from = take_time(s);
    if (!take(s, "-")) return std::nullopt;
    h.morning_until = take_time(s);
    h.evening = !take(s, " evening-off");
    h.morning = !take(s, " morning-off");
    if (!s.empty() || !valid(h)) return std::nullopt;
    return h;
}

std::string encode_table(std::string_view rules) { return std::string(kTablePrefix) + std::string(rules); }

std::optional<std::string_view> decode_table(std::string_view text) {
    if (!take(text, kTablePrefix)) return std::nullopt;
    return text;
}

Settings::Settings(const collection::ParseResult& table) : state(state_of(table)), tables(table.schedule) {}

SavedTables read_tables(Storage* storage, std::optional<collection::Date> today) {
    const auto read = [&](std::string_view key) {
        const auto text = storage ? storage->read(key) : std::nullopt;
        return std::string(text ? decode_table(*text).value_or("") : "");
    };
    SavedTables out{read(kTableKey), read(kNextTableKey)};
    if (today && !out.next.empty()) {
        const auto next = collection::parse_schedule(out.next);
        if (next.ok() && next.schedule.period && *today >= next.schedule.period->from) out = {std::move(out.next), ""};
    }
    return out;
}

Hours read_hours(Storage* storage) {
    const auto text = storage ? storage->read(kHoursKey) : std::nullopt;
    return (text ? decode_hours(*text) : std::nullopt).value_or(Hours{});
}

SaveError save(Storage* storage, const Change& change) {
    if (change.tables) {
        const auto period = [](const std::string& rules) {
            const auto check = collection::check_table(rules);
            return check.ok() ? check.schedule.period : std::nullopt;
        };
        const auto current = period(change.tables->current);
        if (!current) return SaveError::Table;
        if (!change.tables->next.empty()) {
            const auto next = period(change.tables->next);
            if (!next) return SaveError::Next;
            if (next->from <= current->from) return SaveError::Order;
        }
    }
    const auto write = [&](std::string_view key, const std::string& value) { return storage && storage->write(key, value); };
    if (change.tables && (!write(kTableKey, encode_table(change.tables->current)) ||
                          !write(kNextTableKey, change.tables->next.empty() ? "" : encode_table(change.tables->next))))
        return SaveError::Storage;
    if (change.hours && !write(kHoursKey, encode_hours(*change.hours))) return SaveError::Storage;
    return SaveError::None;
}

LoadedSettings load_settings(Storage* storage, const collection::ParseResult& built_in) {
    const std::string prefix = "kyou-board rules: ";
    const auto read = [&](std::string_view key) { return storage ? storage->read(key) : std::nullopt; };
    const auto saved = read(kTableKey);
    const auto current = saved ? parse_saved(*saved) : built_in;

    LoadedSettings out{Settings(current), collection::rules_log_lines(current)};
    out.log.push_back(prefix + (saved ? "saved table" : "built-in table"));
    if (const auto text = read(kNextTableKey); text && !text->empty() && out.settings.state == Settings::State::Ready) {
        auto next = parse_saved(*text);
        if (next.ok() && next.schedule.period && !next.schedule.items.empty()) {
            out.log.push_back(prefix + "next table saved");
            out.settings.tables = collection::Tables(current.schedule, std::move(next.schedule));
        } else {
            out.log.push_back(prefix + "next table unreadable, ignored");
        }
    }
    if (const auto text = read(kHoursKey)) {
        const auto hours = decode_hours(*text);
        if (hours) out.settings.hours = *hours;
        out.log.push_back("kyou-board reminder: hours " + (hours ? encode_hours(*hours).substr(3) : "unreadable, using the defaults"));
    }
    return out;
}

}  // namespace kyou::reminder
