#include "kyou/weather.hpp"

#include <algorithm>
#include <charconv>
#include <memory>

#include "cJSON.h"
#include "kyou/reminder.hpp"

namespace kyou::weather {

using namespace std::chrono;

namespace {

bool digits(std::string_view s, std::size_t size) {
    return s.size() == size && s.find_first_not_of("0123456789") == s.npos;
}

// 全部が数字の並び("-3" も)を読む
std::optional<int> number(std::string_view s) {
    int n = 0;
    const auto [end, ec] = std::from_chars(s.data(), s.data() + s.size(), n);
    if (s.empty() || ec != std::errc{} || end != s.data() + s.size()) return std::nullopt;
    return n;
}

// "2027-01-03"
std::optional<Date> parse_date(std::string_view s) {
    if (s.size() != 10 || s[4] != '-' || s[7] != '-' || !digits(s.substr(0, 4), 4) || !digits(s.substr(5, 2), 2) || !digits(s.substr(8), 2))
        return std::nullopt;
    const Date d{year{*number(s.substr(0, 4))}, month(*number(s.substr(5, 2))), day(*number(s.substr(8)))};
    return d.ok() ? std::optional(d) : std::nullopt;
}

struct Time {
    Date date;
    int hour;
    int minute;
};
// "2027-01-02T11:00:00+09:00"。日本の時刻でなければ読まない
std::optional<Time> parse_time(const cJSON* v) {
    if (!cJSON_IsString(v)) return std::nullopt;
    const std::string_view s = v->valuestring;
    if (s.size() != 25 || s[10] != 'T' || s[13] != ':' || s.substr(16) != ":00+09:00" || !digits(s.substr(11, 2), 2) || !digits(s.substr(14, 2), 2))
        return std::nullopt;
    const auto date = parse_date(s.substr(0, 10));
    const int hour = *number(s.substr(11, 2)), minute = *number(s.substr(14, 2));
    if (!date || hour > 23 || minute > 59) return std::nullopt;
    return Time{*date, hour, minute};
}

const cJSON* get(const cJSON* object, const char* key) { return cJSON_GetObjectItemCaseSensitive(object, key); }

// key の値を持つ並びの中から、code の場所のものを探し、時刻と値(文字列)の組ごとに use を呼ぶ
template <class Use>
void each_value(const cJSON* report, const char* key, const std::string& code, std::string* name, Use use) {
    const cJSON *series = nullptr, *place = nullptr;
    cJSON_ArrayForEach(series, get(report, "timeSeries")) {
        cJSON_ArrayForEach(place, get(series, "areas")) {
            const cJSON* values = get(place, key);
            const cJSON* id = get(get(place, "area"), "code");
            if (!cJSON_IsArray(values) || !cJSON_IsString(id) || id->valuestring != code) continue;
            if (const cJSON* n = get(get(place, "area"), "name"); name && cJSON_IsString(n)) *name = n->valuestring;
            const cJSON* time = cJSON_IsArray(get(series, "timeDefines")) ? get(series, "timeDefines")->child : nullptr;
            for (const cJSON* v = values->child; v && time; v = v->next, time = time->next)
                if (const auto t = parse_time(time); t && cJSON_IsString(v)) use(*t, std::string_view(v->valuestring));
            return;
        }
    }
}

// 語の天気。天気でなければ nullopt。「雨か雪」は先のもの
std::optional<Sky> sky_of(std::string_view word) {
    if (word.starts_with("晴")) return Sky::Sunny;
    if (word.starts_with("くもり")) return Sky::Cloudy;
    const auto rain = word.find("雨"), snow = word.find("雪");
    if (rain == word.npos && snow == word.npos) return std::nullopt;
    return rain < snow ? Sky::Rain : Sky::Snow;
}

std::vector<std::string_view> split(std::string_view s) {
    constexpr std::string_view kWide = "　";
    std::vector<std::string_view> words;
    std::size_t start = 0;
    for (std::size_t i = 0; i <= s.size();) {
        const std::size_t gap = i == s.size() || s[i] == ' ' ? 1 : s.substr(i).starts_with(kWide) ? kWide.size() : 0;
        if (gap == 0) {
            i++;
            continue;
        }
        if (i > start) words.push_back(s.substr(start, i - start));
        start = i += gap;
    }
    return words;
}

std::optional<std::string_view> after(std::string_view text, std::string_view prefix) {
    if (!text.starts_with(prefix)) return std::nullopt;
    return text.substr(prefix.size());
}

}  // namespace

Outlook parse_outlook(std::string_view text) {
    Outlook o;
    const auto rain = text.find("雨"), snow = text.find("雪");
    o.snow = snow < rain;
    const auto words = split(text);
    if (words.empty()) return o;
    o.first = sky_of(words[0]).value_or(Sky::Unknown);
    Link link = Link::Then;  // つなぐ語がない「晴れ 夜 くもり」も、あとで変わる
    for (std::size_t i = 1; i < words.size(); i++) {
        const auto w = words[i];
        if (w == "所により" || w == "では" || (i + 1 < words.size() && words[i + 1] == "では")) break;
        if (w == "時々" || w == "一時" || w == "まで" || w == "朝晩") link = Link::Sometimes;
        else if (w == "後" || w == "のち") link = Link::Then;
        else if (const auto s = sky_of(w); s && *s != o.first) {
            o.link = link;
            o.second = *s;
            break;
        }
    }
    return o;
}

bool valid(const Area& a) { return digits(a.office, 6) && digits(a.code, 6) && digits(a.point, 5); }

std::optional<Forecast> parse_forecast(std::string_view json, const Area& area) {
    const std::unique_ptr<cJSON, decltype(&cJSON_Delete)> root(cJSON_ParseWithLength(json.data(), json.size()), cJSON_Delete);
    // 1 つ目が 3 日先までの予報。2 つ目の週間予報は使わない
    const cJSON* report = cJSON_IsArray(root.get()) ? root->child : nullptr;
    const auto reported = parse_time(get(report, "reportDatetime"));
    if (!reported) return std::nullopt;
    Forecast f;
    f.reported = sys_days{reported->date} + hours{reported->hour} + minutes{reported->minute} - kJstOffset;

    each_value(report, "weathers", area.code, &f.area, [&](const Time& t, std::string_view v) {
        if (!find_day(f, t.date)) f.days.push_back({t.date, parse_outlook(v), {}, {}, {}});
    });
    const auto day_of = [&](const Time& t) {
        const auto it = std::find_if(f.days.begin(), f.days.end(), [&](const Day& d) { return d.date == t.date; });
        return it == f.days.end() ? nullptr : &*it;
    };
    bool any_chance = false;
    each_value(report, "pops", area.code, nullptr, [&](const Time& t, std::string_view v) {
        const auto n = number(v);
        Day* d = day_of(t);
        if (!d || !n || *n < 0 || *n > 100 || t.hour % 6 != 0) return;
        d->chance[t.hour / 6] = n;
        any_chance = true;
    });
    if (!any_chance) return std::nullopt;
    // 0 時の値が朝の最低、9 時の値が日中の最高
    each_value(report, "temps", area.point, nullptr, [&](const Time& t, std::string_view v) {
        const auto n = number(v);
        Day* d = day_of(t);
        if (!d || !n || *n < -60 || *n > 60) return;
        if (t.hour == 0) d->low = n;
        if (t.hour == 9) d->high = n;
    });
    // 発表の日の最低の所には、最高と同じ値が入っている。次の日からは、同じでも本当の値
    if (Day* d = day_of(*reported); d && d->low == d->high) d->low.reset();
    return f;
}

bool fresh(const Forecast& f, sys_seconds now) { return now - f.reported < kExpires; }

const Day* find_day(const Forecast& f, Date date) {
    const auto it = std::find_if(f.days.begin(), f.days.end(), [&](const Day& d) { return d.date == date; });
    return it == f.days.end() ? nullptr : &*it;
}

bool valid(const RainRule& r) { return r.percent >= 30 && r.percent <= 80 && r.percent % 10 == 0 && reminder::valid(r.hours); }

std::optional<Rain> rain_now(const Forecast& f, const RainRule& rule, sys_seconds now, std::optional<Date> confirmed) {
    if (!fresh(f, now)) return std::nullopt;
    const auto jst = to_jst(now);
    const int minute = static_cast<int>(duration_cast<minutes>(jst.time.to_duration()).count());
    const bool morning = rule.hours.morning && minute >= rule.hours.morning_from && minute < rule.hours.morning_until;
    const bool evening = rule.hours.evening && minute >= rule.hours.evening_from;
    if (!morning && !evening) return std::nullopt;

    Rain rain;
    rain.tomorrow = evening;
    rain.date = evening ? Date{sys_days{jst.date} + days{1}} : jst.date;
    const Day* d = confirmed == rain.date ? nullptr : find_day(f, rain.date);
    if (!d) return std::nullopt;
    for (int i = evening ? 0 : minute / (6 * 60); i < kSlots; i++) {
        if (d->chance[i].value_or(-1) < rule.percent) continue;
        if (rain.percent == 0) rain.from = i * 6;
        rain.until = (i + 1) * 6;
        rain.percent = std::max(rain.percent, *d->chance[i]);
    }
    if (rain.percent == 0) return std::nullopt;
    rain.snow = d->outlook.snow;
    return rain;
}

std::string rain_short_text(const Rain& r) {
    return std::string(r.tomorrow ? "明日" : "今日") + (r.snow ? " 雪 " : " 雨 ") + std::to_string(r.percent) + "%";
}

std::string rain_text(const Rain& r) {
    return std::string(r.tomorrow ? "明日" : "今日") + (r.snow ? " 雪 " : " 雨 ") + std::to_string(r.from) + "-" + std::to_string(r.until) + "時 " +
           std::to_string(r.percent) + "%";
}

std::string encode_area(const Area& a) { return "v1 " + a.office + " " + a.code + " " + a.point; }

std::optional<Area> decode_area(std::string_view text) {
    const auto s = after(text, "v1 ");
    if (!s || s->size() != 19 || (*s)[6] != ' ' || (*s)[13] != ' ') return std::nullopt;
    Area a{std::string(s->substr(0, 6)), std::string(s->substr(7, 6)), std::string(s->substr(14))};
    return valid(a) ? std::optional(std::move(a)) : std::nullopt;
}

std::string encode_rain(const RainRule& r) { return "v1 pop=" + std::to_string(r.percent) + reminder::encode_hours(r.hours).substr(2); }

std::optional<RainRule> decode_rain(std::string_view text) {
    const auto s = after(text, "v1 pop=");
    if (!s || s->size() < 2) return std::nullopt;
    const auto percent = number(s->substr(0, 2));
    const auto hours = reminder::decode_hours("v1" + std::string(s->substr(2)));
    if (!percent || !hours) return std::nullopt;
    const RainRule r{*percent, *hours};
    return valid(r) ? std::optional(r) : std::nullopt;
}

std::string encode_confirmed(Date date) { return "v1 " + reminder::iso_date(date); }

std::optional<Date> decode_confirmed(std::string_view text) {
    const auto s = after(text, "v1 ");
    return s ? parse_date(*s) : std::nullopt;
}

}  // namespace kyou::weather
