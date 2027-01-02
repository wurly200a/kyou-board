// 予報の読み取り、地域と条件の設定、雨の判断(REQ-017、REQ-021。phase14 Step 3)。値はすべて架空(場所は東京地方)
#include <gtest/gtest.h>

#include "kyou/notice.hpp"
#include "kyou/weather.hpp"

using namespace std::chrono;
using namespace kyou::weather;

namespace {

const Area kTokyo{"130000", "130010", "44132"};
constexpr Date kToday = year{2026} / 12 / 16, kTomorrow = year{2026} / 12 / 17, kAfter = year{2026} / 12 / 18;

sys_seconds jst(Date d, int h, int m = 0) { return sys_days{d} + hours{h} + minutes{m} - kyou::kJstOffset; }

std::string replace(std::string s, std::string_view from, std::string_view to) {
    const auto at = s.find(from);
    EXPECT_NE(at, s.npos) << from;
    return at == s.npos ? s : s.replace(at, from.size(), to);
}

// 11 時の発表の形。別の区域と地点、週間予報も入っている
const std::string kJson = R"([{"publishingOffice":"気象庁","reportDatetime":"2026-12-16T11:00:00+09:00","timeSeries":[
{"timeDefines":["2026-12-16T11:00:00+09:00","2026-12-17T00:00:00+09:00","2026-12-18T00:00:00+09:00"],"areas":[
 {"area":{"name":"伊豆諸島北部","code":"130020"},"weathers":["雨","雨","雨"]},
 {"area":{"name":"東京地方","code":"130010"},"weatherCodes":["200","212","101"],"weathers":["くもり","くもり　昼過ぎ　から　雨","晴れ　時々　くもり"]}]},
{"timeDefines":["2026-12-16T12:00:00+09:00","2026-12-16T18:00:00+09:00","2026-12-17T00:00:00+09:00","2026-12-17T06:00:00+09:00","2026-12-17T12:00:00+09:00","2026-12-17T18:00:00+09:00"],"areas":[
 {"area":{"name":"伊豆諸島北部","code":"130020"},"pops":["90","90","90","90","90","90"]},
 {"area":{"name":"東京地方","code":"130010"},"pops":["10","20","0","40","60","50"]}]},
{"timeDefines":["2026-12-16T09:00:00+09:00","2026-12-16T00:00:00+09:00","2026-12-17T00:00:00+09:00","2026-12-17T09:00:00+09:00"],"areas":[
 {"area":{"name":"東京","code":"44132"},"temps":["12","12","-1","9"]},{"area":{"name":"大島","code":"44172"},"temps":["15","15","8","14"]}]}]},
{"publishingOffice":"気象庁","reportDatetime":"2026-12-16T11:00:00+09:00","timeSeries":[
{"timeDefines":["2026-12-17T00:00:00+09:00"],"areas":[{"area":{"name":"東京地方","code":"130010"},"pops":["99"]}]}]}])";

Forecast forecast() { return parse_forecast(kJson, kTokyo).value(); }

// 知らせる時刻の中で、明日の予報が出ているもの
Forecast with(std::array<std::optional<int>, kSlots> chance, bool snow = false) {
    return {jst(kToday, 5), "東京地方", {{kToday, {Sky::Cloudy, Link::None, Sky::Unknown, snow}, 9, {}, chance}, {kTomorrow, {}, {}, {}, {80, 0, 0, 0}}}};
}

}  // namespace

TEST(Req017_Forecast, ReadsTheChosenArea) {
    const auto f = forecast();
    EXPECT_EQ(f.reported, jst(kToday, 11));
    EXPECT_EQ(f.area, "東京地方");
    ASSERT_EQ(f.days.size(), 3u);
    // 今日の最低の所には、最高と同じ値が入っているので、使わない
    EXPECT_EQ(f.days[0], (Day{kToday, {Sky::Cloudy}, 12, {}, {{{}, {}, 10, 20}}}));
    EXPECT_EQ(f.days[1], (Day{kTomorrow, {Sky::Cloudy, Link::Then, Sky::Rain}, 9, -1, {{0, 40, 60, 50}}}));
    EXPECT_EQ(f.days[2], (Day{kAfter, {Sky::Sunny, Link::Sometimes, Sky::Cloudy}, {}, {}, {}}));
    EXPECT_EQ(find_day(f, kTomorrow), &f.days[1]);
    EXPECT_EQ(find_day(f, year{2026} / 12 / 19), nullptr);
}

// 形が変わって読めないものを、読めたことにしない(画面に「天気を取れません」と出すため)
TEST(Req017_Forecast, RefusesWhatItCannotRead) {
    for (const std::string& bad : {std::string(), std::string("x"), std::string("{}"), std::string("[]"), std::string("[1]"), kJson.substr(0, 900),
                                   replace(kJson, "reportDatetime", "reported"), replace(kJson, "11:00:00+09:00", "02:00:00Z"),
                                   replace(kJson, "2026-12-16T11", "2026-13-16T11"), replace(kJson, R"("timeSeries")", R"("series")"),
                                   replace(kJson, R"("weatherCodes":["200","212","101"],"weathers")", R"("weather")"),
                                   replace(kJson, R"("pops":["10","20","0","40","60","50"])", R"("pops":["","","","x","101","-1"])"),
                                   replace(kJson, R"("pops":["10","20","0","40","60","50"])", R"("pops":[10,20,0,40,60,50])")})
        EXPECT_FALSE(parse_forecast(bad, kTokyo)) << bad.substr(0, 120);
    EXPECT_FALSE(parse_forecast(kJson, {"130000", "130099", "44132"}));
}

// 明日の最低と最高は、同じ値のことがある
TEST(Req017_Forecast, KeepsEqualTemperaturesOfTomorrow) {
    const auto f = parse_forecast(replace(kJson, R"(["12","12","-1","9"])", R"(["12","12","9","9"])"), kTokyo);
    ASSERT_TRUE(f);
    EXPECT_FALSE(f->days[0].low);
    EXPECT_EQ(f->days[1].low, 9);
}

TEST(Req017_Forecast, WorksWithoutTemperatures) {
    const auto f = parse_forecast(kJson, {"130000", "130010", "99999"});
    ASSERT_TRUE(f);
    EXPECT_FALSE(f->days[1].high);
    EXPECT_EQ(f->days[1].chance[2], 60);
}

TEST(Req017_Outlook, FindsTheMainWeatherAndTheChange) {
    const struct {
        const char* text;
        Outlook want;
    } cases[] = {
        {"晴れ", {Sky::Sunny}},
        {"くもり　時々　晴れ", {Sky::Cloudy, Link::Sometimes, Sky::Sunny}},
        {"雨　後　くもり", {Sky::Rain, Link::Then, Sky::Cloudy}},
        {"くもり　一時　雨　所により　雷　を伴う", {Sky::Cloudy, Link::Sometimes, Sky::Rain}},
        {"晴れ　夕方　から　くもり", {Sky::Sunny, Link::Then, Sky::Cloudy}},
        {"雪　昼過ぎ　から　時々　くもり", {Sky::Snow, Link::Sometimes, Sky::Cloudy, true}},
        {"くもり　昼前　まで　時々　雨か雪", {Sky::Cloudy, Link::Sometimes, Sky::Rain}},
        {"くもり　朝　まで　雪か雨", {Sky::Cloudy, Link::Sometimes, Sky::Snow, true}},
        {"晴れ　夜　くもり", {Sky::Sunny, Link::Then, Sky::Cloudy}},
        {"雪　で　ふぶく　時々　くもり", {Sky::Snow, Link::Sometimes, Sky::Cloudy, true}},
        {"くもり　所により　雪", {Sky::Cloudy, Link::None, Sky::Unknown, true}},  // 一部の場所の雪は絵にしないが、降るなら雪
        {"晴れ　山地　では　昼過ぎ　まで　雪", {Sky::Sunny, Link::None, Sky::Unknown, true}},
        {"雨　時々　雨か雪", {Sky::Rain}},
        {"大雨", {Sky::Rain}},
        {"くもり 時々 雨", {Sky::Cloudy, Link::Sometimes, Sky::Rain}},  // 半角の空白でも
        {"霧", {}},
        {"", {}},
    };
    for (const auto& c : cases) EXPECT_EQ(parse_outlook(c.text), c.want) << c.text;
}

TEST(Req021_Forecast, IsDroppedADayAfterTheLastReport) {
    const auto f = forecast();
    EXPECT_TRUE(fresh(f, jst(kTomorrow, 10, 59)));
    EXPECT_FALSE(fresh(f, jst(kTomorrow, 11)));
}

TEST(Req017_Rain, NoticesInTheMorningWhenTheChanceIsHigh) {
    const auto f = with({{{}, 10, 60, 50}});
    const auto at = [&](int h, int m) { return rain_now(f, {}, jst(kToday, h, m), {}); };
    EXPECT_FALSE(at(5, 59));
    ASSERT_TRUE(at(6, 0));
    EXPECT_EQ(*at(6, 0), (Rain{kToday, false, false, 12, 24, 60}));
    EXPECT_TRUE(at(8, 59));
    EXPECT_FALSE(at(9, 0));
    EXPECT_FALSE(rain_now(f, {}, jst(kToday, 7), kToday));         // 確認した
    EXPECT_TRUE(rain_now(f, {}, jst(kToday, 7), Date{2026y / 12 / 15}));  // 前の日の確認は関係ない
    EXPECT_FALSE(rain_now(with({{{}, 40, 40, 49}}), {}, jst(kToday, 7), {}));
    RainRule off;
    off.hours.morning = false;
    EXPECT_FALSE(rain_now(f, off, jst(kToday, 7), {}));
}

// 終わった枠の雨は知らせない。途中の枠は知らせる
TEST(Req017_Rain, LooksOnlyAtTheRestOfTheDay) {
    RainRule rule;
    rule.hours.morning_from = 5 * 60;
    const auto f = with({{90, 0, 0, 0}});
    EXPECT_TRUE(rain_now(f, rule, jst(kToday, 5, 59), {}));
    EXPECT_FALSE(rain_now(f, rule, jst(kToday, 6), {}));
}

TEST(Req017_Rain, CanNoticeTomorrowInTheEvening) {
    const auto f = forecast();
    EXPECT_FALSE(rain_now(f, {}, jst(kToday, 21), {}));  // はじめは切
    RainRule rule;
    rule.hours.evening = true;
    EXPECT_FALSE(rain_now(f, rule, jst(kToday, 19, 59), {}));
    EXPECT_EQ(rain_now(f, rule, jst(kToday, 20), {}), (Rain{kTomorrow, true, false, 12, 24, 60}));
    EXPECT_FALSE(rain_now(f, rule, jst(kToday, 20), kTomorrow));
    EXPECT_FALSE(rain_now(f, rule, jst(kTomorrow, 7), kTomorrow));  // 前の晩に確認したら、朝は知らせない
    // 日付が変わると、昨日の発表の「明日」が今日になる
    EXPECT_EQ(rain_now(f, rule, jst(kTomorrow, 7), {}), (Rain{kTomorrow, false, false, 12, 24, 60}));
}

TEST(Req021_Rain, OldForecastsGiveNoNotice) {
    auto f = with({{{}, {}, 90, {}}});
    f.reported = jst(kToday, 7) - hours{24};
    EXPECT_TRUE(rain_now(f, {}, jst(kToday, 6, 59), {}));
    EXPECT_FALSE(rain_now(f, {}, jst(kToday, 7), {}));
}

TEST(Req017_Rain, TextFitsInTheBand) {
    const auto rain = rain_now(with({{{}, {}, 60, {}}}), {}, jst(kToday, 7), {});
    ASSERT_TRUE(rain);
    EXPECT_EQ(rain_text(*rain), "今日 雨 12-18時 60%");
    EXPECT_EQ(rain_short_text(*rain), "今日 雨 60%");
    const Rain longest{kTomorrow, true, true, 12, 24, 100};
    EXPECT_EQ(rain_text(longest), "明日 雪 12-24時 100%");
    EXPECT_LE(kyou::text_width(rain_text(longest)), kyou::kBandWidth);
}

TEST(Req017_Settings, AreaRoundTrip) {
    EXPECT_EQ(encode_area(kTokyo), "v1 130000 130010 44132");
    EXPECT_EQ(decode_area("v1 130000 130010 44132"), kTokyo);
    for (const char* bad : {"", "v1", "v2 130000 130010 44132", "v1 130000 130010", "v1 130000 130010 4413x", "v1 ../../ 130010 44132", "v1 130000 130010 441321"})
        EXPECT_FALSE(decode_area(bad)) << bad;
}

TEST(Req017_Settings, RainRuleRoundTrip) {
    EXPECT_EQ(encode_rain({}), "v1 pop=50 evening=20:00 morning=06:00-09:00 evening-off");
    RainRule r{80, {.evening_from = 17 * 60, .morning_from = 4 * 60, .morning_until = 12 * 60, .evening = true, .morning = false}};
    for (const auto& rule : {RainRule{}, r}) EXPECT_EQ(decode_rain(encode_rain(rule)), rule);
    for (const char* bad : {"", "v1 pop=", "v1 pop=20 evening=20:00 morning=06:00-09:00", "v1 pop=90 evening=20:00 morning=06:00-09:00",
                            "v1 pop=55 evening=20:00 morning=06:00-09:00", "v1 pop=50", "v1 pop=50 evening=20:10 morning=06:00-09:00", "v2 pop=50 evening=20:00 morning=06:00-09:00"})
        EXPECT_FALSE(decode_rain(bad)) << bad;
}

TEST(Req017_Settings, ConfirmedDayRoundTrip) {
    EXPECT_EQ(encode_confirmed(kToday), "v1 2026-12-16");
    EXPECT_EQ(decode_confirmed("v1 2026-12-16"), kToday);
    for (const char* bad : {"", "v1 ", "v1 2026-02-30", "v1 2026-12-1", "v2 2026-12-16"}) EXPECT_FALSE(decode_confirmed(bad)) << bad;
}
