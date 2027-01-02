#include "kyou/weather_board.hpp"

#include <algorithm>
#include <cstdio>
#include <utility>

#include "kyou/app.hpp"

namespace kyou::weather {

using namespace std::chrono;

namespace {

constexpr int kScreenWidth = 128;

std::string number(std::optional<int> n, int width) {
    char buf[16];
    if (!n) return std::string(std::max(width - 2, 0), ' ') + "--";
    std::snprintf(buf, sizeof buf, "%*d", width, *n);
    return buf;
}

// 過ぎた枠を除いた降水確率
std::array<std::optional<int>, kSlots> rest_of(const Day& d, const JstDateTime& now) {
    auto chance = d.chance;
    if (d.date == now.date)
        for (int i = 0; i < static_cast<int>(now.time.hours().count()) / 6; i++) chance[i].reset();
    return chance;
}

View::Row row(const char* name, const Forecast& f, Date date, const JstDateTime& now) {
    View::Row r{name, {}, "--/--", "--"};
    const Day* d = find_day(f, date);
    if (!d) return r;
    r.outlook = d->outlook;
    r.temps = number(d->high, 2) + "/" + number(d->low, 0);
    const auto chance = rest_of(*d, now);
    // 空の optional は、どの値よりも小さい
    if (const auto most = *std::max_element(chance.begin(), chance.end())) r.chance = std::to_string(*most) + "%";
    if (r.temps.size() + r.chance.size() > 10) r.chance.pop_back();  // 「-10/-15 100」。% まで入れると、絵に重なる
    return r;
}

}  // namespace

std::string request_path(const Area& area) { return "/bosai/forecast/data/forecast/" + area.office + ".json"; }

Board::Board(std::optional<Area> area, const RainRule& rule, Storage* storage) : area_(std::move(area)), rule_(rule), storage_(storage) {
    if (!storage_) return;
    if (const auto text = storage_->read(kConfirmedKey)) confirmed_ = decode_confirmed(*text);
}

void Board::receive(std::optional<Forecast> forecast) {
    asked_ = true;
    if (forecast) forecast_ = std::move(forecast);
}

std::optional<Rain> Board::rain(std::optional<sys_seconds> now) const {
    return now && forecast_ ? rain_now(*forecast_, rule_, *now, confirmed_) : std::nullopt;
}

void Board::collect(std::optional<sys_seconds> now, std::vector<Notice>& out) const {
    if (const auto r = rain(now)) out.push_back({NoticeKind::Rain, rain_text(*r), rain_short_text(*r)});
}

EnterResult Board::confirm(const Notice&, std::optional<sys_seconds> now) {
    const auto r = rain(now);
    if (!r) return {false, "kyou-board weather: nothing to confirm"};
    confirmed_ = r->date;
    const bool saved = !storage_ || storage_->write(kConfirmedKey, encode_confirmed(r->date));
    return {true, std::string("kyou-board weather: confirmed") + (saved ? "" : "\nkyou-board storage: write failed")};
}

View Board::view(std::optional<sys_seconds> now) const {
    View v;
    if (!area_) {
        v.lines = {"地域が未設定", "－か＋で「ブラウザ", "で設定」を開く"};
    } else if (!now) {
        v.lines[0] = "時刻を合わせています";
    } else if (!forecast_ || !fresh(*forecast_, *now)) {
        if (asked_) v.lines = {"天気を取れません", "つなぎ直しています", ""};
        else v.lines[0] = "取得しています";
    } else {
        const auto jst = to_jst(*now);
        v.area = forecast_->area;
        const auto hour = std::to_string(to_jst(forecast_->reported).time.hours().count()) + "時";
        for (const auto& text : {hour + "発表", hour})
            if (v.reported.empty() && text_width(v.area) + text_width(text) <= kScreenWidth) v.reported = text;
        v.rows = {row("今日", *forecast_, jst.date, jst), row("明日", *forecast_, Date{sys_days{jst.date} + days{1}}, jst)};
        v.slots = "雨";
        const Day* d = find_day(*forecast_, jst.date);
        const auto chance = d ? rest_of(*d, jst) : std::array<std::optional<int>, kSlots>{};
        for (const auto& c : chance) v.slots += " " + number(c, 2);
        if (chance[kSlots - 1]) v.slots += "%";
    }
    return v;
}

void Board::fill(Screen& screen, std::optional<sys_seconds> now) const { screen.weather = view(now); }

}  // namespace kyou::weather
