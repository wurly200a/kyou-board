#include <gtest/gtest.h>

#include <string>
#include <vector>

#include "kyou/collection.hpp"

using namespace std::chrono;
using kyou::collection::Date;
using kyou::collection::EveryNWeeks;
using kyou::collection::Exception;
using kyou::collection::NthWeekday;
using kyou::collection::Schedule;
using kyou::collection::Weekly;
using kyou::collection::WeekdayMask;
using kyou::collection::weekday_bit;
using Codes = std::vector<std::string>;

namespace {

constexpr Date ymd(int y, unsigned m, unsigned d) { return Date{year{y}, month{m}, day{d}}; }

// wurly200a の地域のルール(docs/prompts/phase06.md の Addendum 2026-12-13):
// 火・金 K、木 S、木の F と E は 2 週ごとに交互(2026-12-17 が E)、2026-12-31 と 2027-01-01 は収集なし
Schedule area_schedule() {
    Schedule s;
    s.items = {{"K", "可燃ごみ", "可燃", "fire"}, {"S", "資源ごみ", "資源", "bottle"}, {"F", "不燃ごみ", "不燃", "bulb"}, {"E", "剪定枝木", "枝木", "branch"}};
    s.rules = {
        {"K", Weekly{WeekdayMask(weekday_bit(Tuesday) | weekday_bit(Friday))}},
        {"S", Weekly{weekday_bit(Thursday)}},
        {"E", EveryNWeeks{ymd(2026, 12, 17), 2}},
        {"F", EveryNWeeks{ymd(2026, 12, 24), 2}},
    };
    s.exceptions = {
        {Exception::Kind::Skip, ymd(2026, 12, 31), {}},
        {Exception::Kind::Skip, ymd(2027, 1, 1), {}},
    };
    return s;
}

}  // namespace

// REQ-004: 曜日指定のルール
TEST(Req004_Weekly, MatchesTheGivenWeekdays) {
    const kyou::collection::Rule r = Weekly{WeekdayMask(weekday_bit(Tuesday) | weekday_bit(Friday))};
    EXPECT_TRUE(kyou::collection::matches(r, ymd(2026, 12, 15)));   // 火
    EXPECT_FALSE(kyou::collection::matches(r, ymd(2026, 12, 16)));  // 水
    EXPECT_TRUE(kyou::collection::matches(r, ymd(2026, 12, 18)));   // 金
    EXPECT_TRUE(kyou::collection::matches(r, ymd(2028, 2, 29)));    // 閏日(火)
}

// REQ-004: 第 n 曜日指定のルール(2026-12 の水曜は 2, 9, 16, 23, 30 日)
TEST(Req004_NthWeekday, SecondAndFourthWednesday) {
    const kyou::collection::Rule r = NthWeekday{weekday_bit(Wednesday), (1u << 2) | (1u << 4)};
    std::vector<unsigned> hits;
    for (unsigned d = 1; d <= 31; d++)
        if (kyou::collection::matches(r, ymd(2026, 12, d))) hits.push_back(d);
    EXPECT_EQ(hits, (std::vector<unsigned>{9, 23}));
    EXPECT_TRUE(kyou::collection::matches(r, ymd(2027, 2, 24)));  // 2027-02 の第 4 水曜
}

TEST(Req004_NthWeekday, FifthWeekExistsOnlyInSomeMonths) {
    const kyou::collection::Rule r = NthWeekday{weekday_bit(Wednesday), 1u << 5};
    EXPECT_TRUE(kyou::collection::matches(r, ymd(2026, 12, 30)));
    for (unsigned d = 1; d <= 28; d++) EXPECT_FALSE(kyou::collection::matches(r, ymd(2027, 2, d)));
}

// REQ-004: 隔週(基準日から 2 週ごと。基準日より前にも続く)
TEST(Req004_EveryNWeeks, EveryTwoWeeksFromTheAnchor) {
    const kyou::collection::Rule r = EveryNWeeks{ymd(2026, 12, 17), 2};
    EXPECT_TRUE(kyou::collection::matches(r, ymd(2026, 12, 17)));
    EXPECT_FALSE(kyou::collection::matches(r, ymd(2026, 12, 24)));
    EXPECT_TRUE(kyou::collection::matches(r, ymd(2026, 12, 31)));
    EXPECT_TRUE(kyou::collection::matches(r, ymd(2027, 12, 16)));  // 年をまたいでも 2 週ごと(52 週後)
    EXPECT_TRUE(kyou::collection::matches(r, ymd(2026, 12, 3)));   // 基準日より前
    EXPECT_FALSE(kyou::collection::matches(r, ymd(2026, 12, 10)));
    EXPECT_FALSE(kyou::collection::matches(r, ymd(2026, 12, 18)));  // 別の曜日
}

TEST(Req004_EveryNWeeks, InvalidRulesNeverMatch) {
    EXPECT_FALSE(kyou::collection::matches(EveryNWeeks{ymd(2026, 12, 17), 0}, ymd(2026, 12, 17)));
    EXPECT_FALSE(kyou::collection::matches(Weekly{0x7f}, ymd(2026, 2, 30)));  // 存在しない日付
}

// REQ-004: 任意の日付の品目(wurly200a の地域)
TEST(Req004_ItemsOn, AreaScheduleAroundNewYear) {
    const Schedule s = area_schedule();
    EXPECT_EQ(kyou::collection::items_on(s, ymd(2026, 12, 15)), (Codes{"K"}));
    EXPECT_EQ(kyou::collection::items_on(s, ymd(2026, 12, 16)), (Codes{}));
    EXPECT_EQ(kyou::collection::items_on(s, ymd(2026, 12, 17)), (Codes{"S", "E"}));
    EXPECT_EQ(kyou::collection::items_on(s, ymd(2026, 12, 24)), (Codes{"S", "F"}));
    EXPECT_EQ(kyou::collection::items_on(s, ymd(2026, 12, 29)), (Codes{"K"}));
    EXPECT_EQ(kyou::collection::items_on(s, ymd(2026, 12, 31)), (Codes{}));  // 休み(本来は S E)
    EXPECT_EQ(kyou::collection::items_on(s, ymd(2027, 1, 1)), (Codes{}));    // 休み(本来は K)
    EXPECT_EQ(kyou::collection::items_on(s, ymd(2027, 1, 5)), (Codes{"K"}));
    // 休みの日も収集があったものとして交互が続く
    EXPECT_EQ(kyou::collection::items_on(s, ymd(2027, 1, 7)), (Codes{"S", "F"}));
    EXPECT_EQ(kyou::collection::items_on(s, ymd(2027, 1, 14)), (Codes{"S", "E"}));
}

TEST(Req004_ItemsOn, SkipOneItemAndAdd) {
    Schedule s = area_schedule();
    s.exceptions = {
        {Exception::Kind::Skip, ymd(2026, 12, 17), {"E"}},
        {Exception::Kind::Add, ymd(2026, 12, 19), {"E", "K"}},
    };
    EXPECT_EQ(kyou::collection::items_on(s, ymd(2026, 12, 17)), (Codes{"S"}));
    EXPECT_EQ(kyou::collection::items_on(s, ymd(2026, 12, 19)), (Codes{"K", "E"}));  // 品目の並びの順
}

// スケジューラ: 次の収集日(休みを飛ばす)
TEST(Req004_NextCollection, SkipsHolidays) {
    const Schedule s = area_schedule();
    EXPECT_EQ(kyou::collection::next_collection(s, "E", ymd(2026, 12, 17)), ymd(2026, 12, 17));  // 当日を含む
    EXPECT_EQ(kyou::collection::next_collection(s, "E", ymd(2026, 12, 18)), ymd(2027, 1, 14));   // 12-31 は休み
    EXPECT_EQ(kyou::collection::next_collection(s, "K", ymd(2026, 12, 30)), ymd(2027, 1, 5));
    EXPECT_EQ(kyou::collection::next_collection(s, "F", ymd(2026, 12, 25)), ymd(2027, 1, 7));
}

TEST(Req004_NextCollection, NoneWithinTheLimit) {
    const Schedule s = area_schedule();
    EXPECT_EQ(kyou::collection::next_collection(s, "X", ymd(2026, 12, 17)), std::nullopt);
    EXPECT_EQ(kyou::collection::next_collection(s, "E", ymd(2026, 12, 18), 7), std::nullopt);
}
