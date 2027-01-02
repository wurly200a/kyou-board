// 天気の画面の中身と雨の知らせ(REQ-017、REQ-021。kyou::weather::Board と kyou::App)。予報は架空
#include <gtest/gtest.h>

#include <map>

#include "display_memory.hpp"
#include "kyou/app.hpp"
#include "kyou/ui/font.hpp"
#include "kyou/ui/ui.hpp"

using namespace std::chrono;
using namespace kyou::weather;
using kyou::App;
using kyou::ButtonId;

namespace {

const Area kTokyo{"130000", "130010", "44132"};
constexpr Date kToday = year{2026} / 12 / 16, kTomorrow = year{2026} / 12 / 17;

sys_seconds jst(Date d, int h, int m = 0) { return sys_days{d} + hours{h} + minutes{m} - kyou::kJstOffset; }

Forecast forecast() {
    return {jst(kToday, 5), "東京地方",
            {{kToday, {Sky::Cloudy, Link::Then, Sky::Rain}, 12, {}, {{{}, 10, 60, 50}}},
             {kTomorrow, {Sky::Sunny}, 9, -1, {{0, 0, 20, 100}}}}};
}

struct MemoryStorage : kyou::Storage {
    std::map<std::string, std::string, std::less<>> data;
    bool fail = false;
    std::optional<std::string> read(std::string_view key) override {
        const auto it = data.find(key);
        return it == data.end() ? std::nullopt : std::optional(it->second);
    }
    bool write(std::string_view key, std::string_view value) override {
        if (!fail) data[std::string(key)] = value;
        return !fail;
    }
};

struct NullLed : kyou::Led {
    void set(bool) override {}
};

std::size_t notices(const Board& b, sys_seconds t) {
    std::vector<kyou::Notice> n;
    b.collect(t, n);
    return n.size();
}

}  // namespace

TEST(Req017_Board, PathUsesTheOffice) { EXPECT_EQ(request_path(kTokyo), "/bosai/forecast/data/forecast/130000.json"); }

TEST(Req017_Board, ViewShowsTodayAndTomorrow) {
    Board b(kTokyo);
    b.receive(forecast());
    auto v = b.view(jst(kToday, 7));
    EXPECT_EQ(v.lines[0], "");
    EXPECT_EQ(v.area, "東京地方");
    EXPECT_EQ(v.reported, "5時発表");
    EXPECT_EQ(v.rows[0], (View::Row{"今日", {Sky::Cloudy, Link::Then, Sky::Rain}, "12/--", "60%"}));
    EXPECT_EQ(v.rows[1], (View::Row{"明日", {Sky::Sunny}, " 9/-1", "100%"}));
    EXPECT_EQ(v.slots, "雨 -- 10 60 50%");
    // 過ぎた枠は出さない
    v = b.view(jst(kToday, 18));
    EXPECT_EQ(v.rows[0].chance, "50%");
    EXPECT_EQ(v.slots, "雨 -- -- -- 50%");
    // 日付が変わると、明日の予報が今日になる。明後日の分は発表にない
    v = b.view(jst(kTomorrow, 0));
    EXPECT_EQ(v.rows[0], (View::Row{"今日", {Sky::Sunny}, " 9/-1", "100%"}));
    EXPECT_EQ(v.rows[1], (View::Row{"明日", {}, "--/--", "--"}));
    EXPECT_EQ(v.slots, "雨  0  0 20 100%");
}

TEST(Req017_Board, LongAreaNamesShortenTheReportTime) {
    Board b(kTokyo);
    auto f = forecast();
    f.area = "種子島・屋久島地方";  // 気象庁の区域でいちばん長い
    b.receive(f);
    EXPECT_EQ(b.view(jst(kToday, 7)).reported, "5時");
    f.area = std::string(f.area) + "地方";
    b.receive(f);
    EXPECT_EQ(b.view(jst(kToday, 7)).reported, "");
}

// REQ-021: 取れないときはそれが分かり、古い天気を出し続けない
TEST(Req021_Board, OldForecastIsNotShown) {
    Board b(kTokyo);
    EXPECT_EQ(b.view({}).lines[0], "時刻を合わせています");
    EXPECT_EQ(b.view(jst(kToday, 7)).lines[0], "取得しています");
    b.receive({});
    EXPECT_EQ(b.view(jst(kToday, 7)).lines[0], "天気を取れません");
    b.receive(forecast());
    EXPECT_EQ(b.view(jst(kToday, 7)).lines[0], "");
    b.receive({});  // 1 回の失敗では消さない
    EXPECT_EQ(b.view(jst(kTomorrow, 4, 59)).lines[0], "");
    EXPECT_EQ(b.view(jst(kTomorrow, 5)).lines[0], "天気を取れません");
    EXPECT_EQ(b.view({}).lines[0], "時刻を合わせています");
}

TEST(Req017_Board, WithoutAnAreaItSaysSo) {
    Board b;
    EXPECT_EQ(b.view(jst(kToday, 7)).lines[0], "地域が未設定");
    EXPECT_EQ(notices(b, jst(kToday, 7)), 0u);
}

TEST(Req017_Board, ConfirmingIsSavedForTheDay) {
    MemoryStorage storage;
    {
        Board b(kTokyo, {}, &storage);
        b.receive(forecast());
        ASSERT_EQ(notices(b, jst(kToday, 7)), 1u);
        EXPECT_EQ(b.confirm({}, jst(kToday, 7)).log, "kyou-board weather: confirmed");
        EXPECT_EQ(notices(b, jst(kToday, 7)), 0u);
        EXPECT_FALSE(b.confirm({}, jst(kToday, 7)).changed);
    }
    EXPECT_EQ(storage.data.at("rain-ok"), "v1 2026-12-16");
    Board b(kTokyo, {}, &storage);  // 再起動
    b.receive(forecast());
    EXPECT_EQ(notices(b, jst(kToday, 8)), 0u);
    auto next = forecast();
    next.reported = jst(kTomorrow, 5);
    b.receive(next);
    EXPECT_EQ(notices(b, jst(kTomorrow, 7)), 1u);
    storage.fail = true;
    EXPECT_EQ(b.confirm({}, jst(kTomorrow, 7)).log, "kyou-board weather: confirmed\nkyou-board storage: write failed");
}

// どの画面でも帯に出て、Enter で確認する。LED も点滅する
TEST(Req017_App, RainIsNoticedOnEveryPage) {
    NullLed led;
    kyou::info::Board first("kyou-7f3a");
    Board b(kTokyo);
    b.receive(forecast());
    App app({&b}, led, &first);
    auto u = app.update(jst(kToday, 7));
    ASSERT_TRUE(u.redraw && u.redraw->weather && u.redraw->band);
    EXPECT_EQ(u.redraw->band->text, "今日 雨 12-24時 60%");
    EXPECT_EQ(u.log, "kyou-board led: blink");
    for (int i = 0; i < App::kEnterHoldTicks; i++) app.update(jst(kToday, 7));
    EXPECT_EQ(app.on_event({kyou::ButtonAction::Press, kyou::InputSource::Uart, ButtonId::Enter}, jst(kToday, 7)), "kyou-board weather: confirmed");
    u = app.update(jst(kToday, 7), false);
    EXPECT_FALSE(u.redraw->band);
    EXPECT_EQ(u.log, "kyou-board led: off");
}

// いちばん長い気温と降水確率でも、絵や文字が重ならない
TEST(Req017_Screen, LongestTemperaturesDoNotOverlap) {
    for (const int chance : {90, 100}) {
        Board b(kTokyo);
        auto f = forecast();
        f.days[0].high = -10;
        f.days[0].low = -15;
        f.days[0].chance[2] = chance;
        b.receive(f);
        kyou::Screen s;
        b.fill(s, jst(kToday, 7));
        EXPECT_EQ(s.weather->rows[0].temps, "-10/-15");
        EXPECT_EQ(s.weather->rows[0].chance, chance == 100 ? "100" : "90%");
        kyou::host::MemoryDisplay mem;
        kyou::ui::Ui ui(mem);
        ui.show(s);
        ui.refresh();
        for (int y = 17; y < 31; y++) {
            EXPECT_FALSE(mem.last.lit(65, y)) << y;   // 2 つ目の絵と気温の間
            EXPECT_FALSE(mem.last.lit(108, y)) << y;  // 気温と降水確率の間
        }
    }
}
