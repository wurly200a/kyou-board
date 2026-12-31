// ルールのテキストを読む(ADR-0022)。書式:
//   # コメント(行の途中の # 以降も)。空の行は無視
//   item <記号> <名前> [short=<表示名>] [icon=<アイコン>]
//                                            品目。名前は行の残り(空白を含んでよい)。short= を省けば名前の先頭 2 文字(ADR-0026)
//   <記号> weekly <曜日>...                  毎週
//   <記号> nth <n>... <曜日>...              第 n 曜日(n = 1〜5)
//   <記号> every <n> weeks from <日付>       基準日から n 週ごと
//     ルールの後ろに条件を付けられる: months=<月>,<月>...(その月だけ)、from=<日付>、until=<日付>(両端を含む)
//   period <始まり> <終わり>                 表の期間(両端を含む。1 つだけ。省けば期限なし)
//   skip <日付> [<記号>...]                  その日の品目を取り消す(記号なしは全品目)
//   add <日付> <記号>...                     その日に品目を足す
//   曜日は sun mon tue wed thu fri sat、日付は YYYY-MM-DD。ルール・例外の記号は item で先に書く
#include <algorithm>
#include <array>
#include <charconv>

#include "kyou/collection.hpp"

namespace kyou::collection {

namespace {

std::vector<std::string_view> split(std::string_view line) {
    std::vector<std::string_view> out;
    std::size_t i = 0;
    while (i < line.size()) {
        while (i < line.size() && (line[i] == ' ' || line[i] == '\t')) i++;
        std::size_t j = i;
        while (j < line.size() && line[j] != ' ' && line[j] != '\t') j++;
        if (j > i) out.push_back(line.substr(i, j - i));
        i = j;
    }
    return out;
}

std::string_view trim(std::string_view s) {
    while (!s.empty() && (s.front() == ' ' || s.front() == '\t')) s.remove_prefix(1);
    while (!s.empty() && (s.back() == ' ' || s.back() == '\t' || s.back() == '\r')) s.remove_suffix(1);
    return s;
}

std::optional<int> to_int(std::string_view s) {
    int v = 0;
    auto [p, ec] = std::from_chars(s.data(), s.data() + s.size(), v);
    if (ec != std::errc{} || p != s.data() + s.size()) return std::nullopt;
    return v;
}

std::optional<std::chrono::weekday> to_weekday(std::string_view s) {
    static constexpr std::array<std::string_view, 7> names{"sun", "mon", "tue", "wed", "thu", "fri", "sat"};
    for (unsigned i = 0; i < names.size(); i++)
        if (s == names[i]) return std::chrono::weekday{i};
    return std::nullopt;
}

std::optional<Date> to_date(std::string_view s) {
    if (s.size() != 10 || s[4] != '-' || s[7] != '-') return std::nullopt;
    auto y = to_int(s.substr(0, 4)), m = to_int(s.substr(5, 2)), d = to_int(s.substr(8, 2));
    if (!y || !m || !d || *m < 1 || *d < 1) return std::nullopt;
    const Date date{std::chrono::year{*y}, std::chrono::month{unsigned(*m)}, std::chrono::day{unsigned(*d)}};
    if (!date.ok()) return std::nullopt;
    return date;
}

bool is_keyword(std::string_view s) { return s == "item" || s == "skip" || s == "add" || s == "period"; }

// UTF-8 の先頭 n 文字
std::string utf8_prefix(std::string_view s, int n) {
    std::size_t i = 0;
    for (int k = 0; k < n && i < s.size(); k++) {
        i++;
        while (i < s.size() && (static_cast<unsigned char>(s[i]) & 0xC0) == 0x80) i++;
    }
    return std::string(s.substr(0, i));
}

bool known_icon(std::string_view name) {
    for (auto n : kIconNames)
        if (n == name) return true;
    return false;
}

class Parser {
public:
    ParseResult result;

    bool full() const { return result.errors.size() >= kMaxErrors; }

    void line(int no, std::string_view raw) {
        no_ = no;
        if (auto hash = raw.find('#'); hash != std::string_view::npos) raw = raw.substr(0, hash);
        raw = trim(raw);
        const auto t = split(raw);
        if (t.empty()) return;
        if (t[0] == "item") return item(t, raw);
        if (t[0] == "skip" || t[0] == "add") return exception(t);
        if (t[0] == "period") return period(t);
        if (t.size() >= 2 && (t[1] == "weekly" || t[1] == "nth" || t[1] == "every")) return rule(t);
        error("unknown line '" + std::string(raw) + "'");
    }

private:
    int no_ = 0;

    void error(std::string message) { result.errors.push_back({no_, std::move(message)}); }

    bool known(std::string_view code) {
        for (const auto& i : result.schedule.items)
            if (i.code == code) return true;
        error("unknown item '" + std::string(code) + "' (declare it with 'item' first)");
        return false;
    }

    void item(const std::vector<std::string_view>& t, std::string_view raw) {
        if (t.size() < 3) return error("item needs a code and a name: item <code> <name>");
        if (is_keyword(t[1])) return error("'" + std::string(t[1]) + "' cannot be an item code");
        for (const auto& i : result.schedule.items)
            if (i.code == t[1]) return error("item '" + std::string(t[1]) + "' is declared twice");
        // 後ろから key=value を取り出し、残りを名前にする
        std::size_t end = t.size();
        std::string short_name, icon;
        while (end > 3 && t[end - 1].find('=') != std::string_view::npos) {
            const auto kv = t[end - 1];
            const auto eq = kv.find('=');
            const auto key = kv.substr(0, eq), value = kv.substr(eq + 1);
            if (value.empty()) return error("empty value: '" + std::string(kv) + "'");
            if (key == "short") {
                short_name = value;
            } else if (key == "icon") {
                if (!known_icon(value)) return error("unknown icon '" + std::string(value) + "' (use fire bottle bulb branch)");
                icon = value;
            } else {
                return error("unknown option '" + std::string(key) + "' (use short= icon=)");
            }
            end--;
        }
        const auto* name_end = t[end - 1].data() + t[end - 1].size();
        const auto name = std::string_view(t[2].data(), name_end - t[2].data());
        if (short_name.empty()) short_name = utf8_prefix(name, 2);
        result.schedule.items.push_back({std::string(t[1]), std::string(name), short_name, icon});
    }

    // 曜日の並びを読む(from から最後まで)。1 つもなければ、または誤りがあれば nullopt
    std::optional<WeekdayMask> weekdays(const std::vector<std::string_view>& t, std::size_t from) {
        WeekdayMask mask = 0;
        for (std::size_t i = from; i < t.size(); i++) {
            auto wd = to_weekday(t[i]);
            if (!wd) {
                error("unknown weekday '" + std::string(t[i]) + "' (use sun mon tue wed thu fri sat)");
                return std::nullopt;
            }
            mask |= weekday_bit(*wd);
        }
        if (mask == 0) {
            error("no weekday");
            return std::nullopt;
        }
        return mask;
    }

    void period(const std::vector<std::string_view>& t) {
        if (result.schedule.period) return error("period is declared twice");
        if (t.size() != 3) return error("period needs two dates: period <YYYY-MM-DD> <YYYY-MM-DD>");
        const auto from = to_date(t[1]), until = to_date(t[2]);
        if (!from || !until) return error("bad date '" + std::string(from ? t[2] : t[1]) + "' (use YYYY-MM-DD)");
        if (*until < *from) return error("the period ends before it starts");
        result.schedule.period = Period{*from, *until};
    }

    // months= の値(コンマ区切りの 1〜12)。誤りなら 0
    static std::uint16_t months(std::string_view s) {
        std::uint16_t mask = 0;
        for (;;) {
            const auto comma = s.find(',');
            const auto m = to_int(s.substr(0, comma));
            if (!m || *m < 1 || *m > 12) return 0;
            mask |= std::uint16_t(1u << *m);
            if (comma == s.npos) return mask;
            s.remove_prefix(comma + 1);
        }
    }

    // ルールの後ろの key=value を t から取り除いて r に入れる。誤りがあれば false
    bool conditions(std::vector<std::string_view>& t, ItemRule& r) {
        while (t.size() > 2 && t.back().find('=') != std::string_view::npos) {
            const auto kv = t.back();
            const auto eq = kv.find('=');
            const auto key = kv.substr(0, eq), value = kv.substr(eq + 1);
            const bool again = (key == "months" && r.months) || (key == "from" && r.from) || (key == "until" && r.until);
            if (again) return error("'" + std::string(key) + "=' is given twice"), false;
            if (key == "months") {
                r.months = months(value);
                if (!r.months) return error("bad months '" + std::string(value) + "' (use 1 to 12, like 5,6,7)"), false;
            } else if (key == "from" || key == "until") {
                const auto d = to_date(value);
                if (!d) return error("bad date '" + std::string(value) + "' (use YYYY-MM-DD)"), false;
                (key == "from" ? r.from : r.until) = d;
            } else {
                return error("unknown option '" + std::string(key) + "' (use months= from= until=)"), false;
            }
            t.pop_back();
        }
        if (r.from && r.until && *r.until < *r.from) return error("until is before from"), false;
        return true;
    }

    void rule(std::vector<std::string_view> t) {
        if (!known(t[0])) return;
        ItemRule r{std::string(t[0]), Weekly{0}};
        if (!conditions(t, r)) return;
        const auto push = [&](const Rule& rule) {
            r.rule = rule;
            result.schedule.rules.push_back(r);
        };
        if (t[1] == "weekly") {
            if (auto m = weekdays(t, 2)) push(Weekly{*m});
        } else if (t[1] == "nth") {
            std::uint8_t nths = 0;
            std::size_t i = 2;
            for (; i < t.size(); i++) {
                auto n = to_int(t[i]);
                if (!n) break;
                if (*n < 1 || *n > 5) return error("nth must be 1 to 5: '" + std::string(t[i]) + "'");
                nths |= std::uint8_t(1u << *n);
            }
            if (nths == 0) return error("nth needs numbers: <code> nth <n>... <weekday>...");
            if (auto m = weekdays(t, i)) push(NthWeekday{*m, nths});
        } else {
            if (t.size() != 6 || t[3] != "weeks" || t[4] != "from")
                return error("every needs: <code> every <n> weeks from <YYYY-MM-DD>");
            auto n = to_int(t[2]);
            if (!n || *n < 1) return error("weeks must be 1 or more: '" + std::string(t[2]) + "'");
            auto d = to_date(t[5]);
            if (!d) return error("bad date '" + std::string(t[5]) + "' (use YYYY-MM-DD)");
            push(EveryNWeeks{*d, *n});
        }
    }

    void exception(const std::vector<std::string_view>& t) {
        const bool skip = t[0] == "skip";
        if (t.size() < 2) return error(std::string(t[0]) + " needs a date");
        auto d = to_date(t[1]);
        if (!d) return error("bad date '" + std::string(t[1]) + "' (use YYYY-MM-DD)");
        if (!skip && t.size() < 3) return error("add needs items: add <YYYY-MM-DD> <code>...");
        Exception e{skip ? Exception::Kind::Skip : Exception::Kind::Add, *d, {}};
        for (std::size_t i = 2; i < t.size(); i++) {
            if (!known(t[i])) return;
            if (std::find(e.items.begin(), e.items.end(), t[i]) != e.items.end())
                return error("item '" + std::string(t[i]) + "' is given twice");
            e.items.emplace_back(t[i]);
        }
        result.schedule.exceptions.push_back(std::move(e));
    }
};

}  // namespace

std::vector<std::string> rules_log_lines(const ParseResult& r) {
    std::vector<std::string> out;
    if (r.ok()) {
        out.push_back("kyou-board rules: " + std::to_string(r.schedule.items.size()) + " items, " +
                      std::to_string(r.schedule.rules.size()) + " rules, " +
                      std::to_string(r.schedule.exceptions.size()) + " exceptions");
    }
    for (const auto& e : r.errors)
        out.push_back("kyou-board rules: error line " + std::to_string(e.line) + ": " + e.message);
    return out;
}

ParseResult parse_schedule(std::string_view text) {
    Parser p;
    int no = 1;
    while (!text.empty() && !p.full()) {
        const auto nl = text.find('\n');
        p.line(no++, text.substr(0, nl));
        if (nl == std::string_view::npos) break;
        text.remove_prefix(nl + 1);
    }
    return std::move(p.result);
}

}  // namespace kyou::collection
