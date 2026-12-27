#include "kyou/meals_board.hpp"

#include <algorithm>
#include <cstdio>
#include <utility>

#include "kyou/app.hpp"
#include "kyou/reminder.hpp"

namespace kyou::meals {

namespace {

using namespace std::chrono;

constexpr auto kStale = 1h;            // 最後の成功からこれだけたったら、表の代わりに「取得できません」
constexpr std::size_t kSummaryAt = 3;  // これ以上の変更は 1 件の知らせにまとめる
constexpr int kQuietFrom = 22;         // この時から
constexpr int kQuietUntil = 6;         // この時までは、LED を点滅させない

std::string first_char(const std::string& name) {
    if (name.empty()) return "?";
    std::size_t n = 1;
    while (n < name.size() && (static_cast<unsigned char>(name[n]) & 0xC0) == 0x80) n++;
    return name.substr(0, n);
}

std::string day_label(year_month_day date) {
    static constexpr const char* kWeekday[] = {"日", "月", "火", "水", "木", "金", "土"};
    char num[8];
    std::snprintf(num, sizeof num, "%2u", static_cast<unsigned>(date.day()));
    return std::string(num) + kWeekday[weekday{sys_days{date}}.c_encoding()];
}

// "最後の取得 15:00"。今日でなければ "最後の取得 26日15:00"
std::string last_fetch(sys_seconds at, year_month_day today) {
    const auto t = to_jst(at);
    char buf[24];
    if (t.date == today)
        std::snprintf(buf, sizeof buf, "%d:%02d", static_cast<int>(t.time.hours().count()), static_cast<int>(t.time.minutes().count()));
    else
        std::snprintf(buf, sizeof buf, "%u日%d:%02d", static_cast<unsigned>(t.date.day()), static_cast<int>(t.time.hours().count()),
                      static_cast<int>(t.time.minutes().count()));
    return std::string("最後の取得 ") + buf;
}

std::string change_text(const Change& c) {
    return std::string(c.day == 0 ? "今日" : "明日") + (c.dinner ? "夕 " : "昼 ") + first_char(c.name) + " " + meal_mark(c.from) + "→" +
           meal_mark(c.to);
}

}  // namespace

std::string request_path(year_month_day today) {
    return "/api/meals?date=" + reminder::iso_date(today) + "&days=" + std::to_string(kDays);
}

std::string meal_mark(Meal meal) {
    const auto cp = kMealMark + static_cast<char32_t>(meal);
    return {static_cast<char>(0xE0 | (cp >> 12)), static_cast<char>(0x80 | ((cp >> 6) & 0x3F)), static_cast<char>(0x80 | (cp & 0x3F))};
}

Board::Board(Storage* storage) : storage_(storage) {
    if (!storage_) return;
    const auto text = storage_->read(kConfirmedKey);
    if (text) confirmed_ = decode_confirmed(*text);
    storage_log_ = std::string("kyou-board meals: ") + (confirmed_ ? "restored" : text ? "unreadable, ignored" : "nothing saved");
}

void Board::receive(Fetched fetched, sys_seconds now) {
    denied_ = fetched.status == Fetched::Status::Denied;
    if (fetched.status != Fetched::Status::Ok || !fetched.plan) return;
    plan_ = std::move(fetched.plan);
    last_ok_ = now;
}

std::string Board::save(const Confirmed& confirmed) {
    if (confirmed_ == confirmed) return "";
    confirmed_ = confirmed;
    if (!storage_ || storage_->write(kConfirmedKey, encode_confirmed(confirmed))) return "";
    return "kyou-board storage: write failed";
}

std::string Board::tick(std::optional<sys_seconds> now) {
    if (!now) return "";
    if (!since_) since_ = now;
    if (!plan_) return "";
    const auto jst = to_jst(*now);
    const auto plan = starting_at(*plan_, jst.date);
    std::vector<Change> changes;
    std::string log;
    if (plan) {
        auto r = review(confirmed_, *plan, jst);
        log = save(r.confirmed);
        changes = std::move(r.changes);
    }
    if (changes == changes_) return log;
    changes_ = std::move(changes);
    revision_++;
    // 名前と中身はログに出さない
    return log + (log.empty() ? "" : "\n") + "kyou-board meals: " + std::to_string(changes_.size()) + " unconfirmed";
}

void Board::collect(std::optional<sys_seconds> now, std::vector<Notice>& out) const {
    if (!now || changes_.empty()) return;
    const auto hour = to_jst(*now).time.hours().count();
    const bool quiet = hour >= kQuietFrom || hour < kQuietUntil;
    if (changes_.size() >= kSummaryAt) {
        const auto text = "食事の変更 " + std::to_string(changes_.size()) + "件";
        out.push_back({NoticeKind::Meal, text, text, quiet, revision_});
        return;
    }
    for (const auto& c : changes_) out.push_back({NoticeKind::Meal, change_text(c), change_text(c), quiet, revision_});
}

EnterResult Board::confirm(const Notice& notice, std::optional<sys_seconds>) {
    std::vector<Change> done;
    if (notice.revision == revision_ && confirmed_) {
        if (changes_.size() >= kSummaryAt) {
            done = changes_;
        } else {
            const auto it = std::find_if(changes_.begin(), changes_.end(), [&](const Change& c) { return change_text(c) == notice.text; });
            if (it != changes_.end()) done.push_back(*it);
        }
    }
    if (done.empty()) return {false, "kyou-board meals: nothing to confirm"};
    auto next = *confirmed_;
    meals::confirm(next, done);
    const auto failed = save(next);
    std::erase_if(changes_, [&](const Change& c) { return std::find(done.begin(), done.end(), c) != done.end(); });
    revision_++;
    return {true, "kyou-board meals: confirmed " + std::to_string(done.size()) + (failed.empty() ? "" : "\n" + failed)};
}

EnterResult Board::enter(std::optional<sys_seconds>) { return {false, "kyou-board meals: nothing to confirm"}; }

View Board::view(std::optional<sys_seconds> now) const {
    View v;
    if (!now) {
        v.lines = {"時刻を合わせています", "Wi-Fi を確かめて"};
        return v;
    }
    const auto today = to_jst(*now).date;
    const auto from = last_ok_ ? last_ok_ : since_;
    // トークンの違いは、待っても直らない。まだ一度も取れていなければ、1 時間を待たずに出す
    if ((from && *now - *from >= kStale) || (denied_ && !last_ok_)) {
        v.lines = {"取得できません", denied_ ? "トークンを確かめて" : last_ok_ ? last_fetch(*last_ok_, today) : ""};
        return v;
    }
    const auto plan = plan_ ? starting_at(*plan_, today) : std::nullopt;
    if (!plan || plan->people.empty()) {
        v.lines[0] = plan ? "予定がありません" : "取得しています";
        return v;
    }
    for (int d = 0; d < kDays; d++) v.days[d] = day_label(year_month_day{sys_days{today} + days{d}});
    const std::size_t groups = (plan->people.size() + kColumns - 1) / kColumns;
    const std::size_t begin = kColumns * (static_cast<std::size_t>(now->time_since_epoch().count() / kGroupSeconds) % groups);
    for (std::size_t i = begin; i < std::min(begin + kColumns, plan->people.size()); i++) {
        const auto& p = plan->people[i];
        View::Column col{first_char(p.name), p.days};
        for (const auto& c : changes_)
            if (c.id == p.id) col.changed[c.day][c.dinner] = true;
        v.columns.push_back(std::move(col));
    }
    return v;
}

void Board::fill(Screen& screen, std::optional<sys_seconds> now) const { screen.meals = view(now); }

}  // namespace kyou::meals
