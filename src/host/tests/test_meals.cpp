// go-han の予定の解析・比較・保存の形(REQ-010、REQ-011)。名前と予定は架空
#include <gtest/gtest.h>

#include "kyou/meals.hpp"

using namespace std::chrono;
using namespace kyou::meals;

namespace {

constexpr year_month_day k27{year{2026}, month{12}, day{27}};
constexpr year_month_day k28{year{2026}, month{12}, day{28}};
constexpr Meal X = Meal::None, H = Meal::Home, B = Meal::Bento, U = Meal::Unknown;

kyou::JstDateTime at(year_month_day d, int h, int m = 0) { return {d, hh_mm_ss<seconds>{hours{h} + minutes{m}}}; }

// 2 人・3 日。2 人目は 1 日目だけ違う
Plan plan(year_month_day first = k27) {
    return {first, {{1, "父", {{{B, H}, {B, X}, {H, H}}}}, {2, "太郎", {{{H, H}, {B, H}, {X, X}}}}}};
}

// 何も変わっていない状態から始める
Confirmed confirmed_plan() { return review(std::nullopt, plan(), at(k27, 8)).confirmed; }

}  // namespace

TEST(Req010_Meals, ParsesThreeDaysAndAppliesDefaults) {
    const auto p = parse_plan(R"({
      "2026-12-28":[{"user_id":1,"user_name":"父","lunch":1,"dinner":0,"defaultLunch":3,"defaultDinner":2}],
      "2026-12-27":[{"user_id":1,"user_name":"父","lunch":0,"dinner":3,"defaultLunch":2,"defaultDinner":2},
                    {"user_id":7,"user_name":"太郎","lunch":0,"dinner":9,"defaultLunch":0,"defaultDinner":2}],
      "2026-12-29":[]})", k27);
    ASSERT_TRUE(p);
    EXPECT_EQ(*p, (Plan{k27, {{1, "父", {{{H, B}, {X, H}, {U, U}}}}, {7, "太郎", {{{U, U}, {U, U}, {U, U}}}}}}));
}

TEST(Req010_Meals, RejectsWhatIsNotThePlan) {
    for (const char* s : {"", "null", "[]", "{", "<html>", R"({"error":"x"})", R"({"2026-12-28":[]})", R"({"2026-12-27":3})"})
        EXPECT_FALSE(parse_plan(s, k27)) << s;
    EXPECT_TRUE(parse_plan(R"({"2026-12-27":[]})", k27));  // 誰もいないのは、正しい応答
    const auto p = parse_plan(R"({"2026-12-27":[3,null,{"user_name":"父"},{"user_id":"1"},{"user_id":2}]})", k27);
    ASSERT_TRUE(p);
    ASSERT_EQ(p->people.size(), 1u);
    EXPECT_EQ(p->people[0].name, "");
}

TEST(Req010_Meals, LimitsPeople) {
    std::string s = R"({"2026-12-27":[)";
    for (int i = 1; i <= 40; i++) s += (i > 1 ? "," : "") + (R"({"user_id":)" + std::to_string(i)) + "}";
    EXPECT_EQ(parse_plan(s + "]}", k27)->people.size(), kMaxPeople);
}

TEST(Req010_Meals, ShiftsWhenTheDayChanges) {
    const auto p = starting_at(plan(), k28);
    ASSERT_TRUE(p);
    EXPECT_EQ(p->first, k28);
    EXPECT_EQ(p->people[0].days, (std::array<DayMeals, 3>{{{B, X}, {H, H}, {U, U}}}));
    EXPECT_EQ(*starting_at(plan(), k27), plan());
    EXPECT_FALSE(starting_at(plan(), year{2026} / 12 / 30));
    EXPECT_FALSE(starting_at(plan(), year{2026} / 12 / 26));
}

// 初めての取得では知らせない
TEST(Req011_Review, FirstFetchIsSilent) {
    const auto r = review(std::nullopt, plan(), at(k27, 8));
    EXPECT_TRUE(r.changes.empty());
    EXPECT_EQ(encode_confirmed(r.confirmed), "v1 2026-12-27 1:3231 2:2232");
    EXPECT_TRUE(review(r.confirmed, plan(), at(k27, 9)).changes.empty());
}

// 今日と明日の変更を、近い食事から順に知らせる。明後日は知らせない
TEST(Req011_Review, ChangesInOrderOfMeals) {
    auto p = plan();
    p.people[0].days[1].dinner = H;  // 父 明日夕
    p.people[0].days[0].dinner = X;  // 父 今日夕
    p.people[1].days[0].lunch = B;   // 太郎 今日昼
    p.people[1].days[2].lunch = H;   // 明後日
    const auto r = review(confirmed_plan(), p, at(k27, 8));
    EXPECT_EQ(r.changes, (std::vector<Change>{{2, "太郎", 0, false, H, B}, {1, "父", 0, true, H, X}, {1, "父", 1, true, X, H}}));
    EXPECT_EQ(r.confirmed, confirmed_plan());  // 確認するまで変えない
}

// 確認すると、同じ変更を二度知らせない。確認しないうちは、何度比べても残る
TEST(Req011_Review, ConfirmedOnce) {
    auto p = plan();
    p.people[1].days[1].dinner = X;
    auto r = review(confirmed_plan(), p, at(k27, 8));
    ASSERT_EQ(r.changes.size(), 1u);
    ASSERT_EQ(review(r.confirmed, p, at(k27, 9)).changes, r.changes);
    confirm(r.confirmed, r.changes);
    EXPECT_TRUE(review(r.confirmed, p, at(k27, 10)).changes.empty());
    p.people[1].days[1].dinner = B;  // もう一度変わったら、確認したところからの変更になる
    EXPECT_EQ(review(r.confirmed, p, at(k27, 11)).changes, (std::vector<Change>{{2, "太郎", 1, true, X, B}}));
}

TEST(Req011_Review, RevertedChangeDisappears) {
    auto p = plan();
    p.people[0].days[0].lunch = X;
    const auto r = review(confirmed_plan(), p, at(k27, 8));
    ASSERT_EQ(r.changes.size(), 1u);
    EXPECT_TRUE(review(r.confirmed, plan(), at(k27, 9)).changes.empty());
}

// 昼は 13:00、夕は 20:00 から、過ぎたものとして知らせずに受け入れる
TEST(Req011_Review, PassedMealsAreSilent) {
    auto p = plan();
    p.people[0].days[0] = {X, X};
    const auto c = confirmed_plan();
    EXPECT_EQ(review(c, p, at(k27, 12, 59)).changes.size(), 2u);
    EXPECT_EQ(review(c, p, at(k27, 13)).changes, (std::vector<Change>{{1, "父", 0, true, H, X}}));
    EXPECT_EQ(review(c, p, at(k27, 19, 59)).changes.size(), 1u);
    const auto r = review(c, p, at(k27, 20));
    EXPECT_TRUE(r.changes.empty());
    EXPECT_EQ(r.confirmed.people[0].days[0], (DayMeals{X, X}));
}

// 日付が変わると、昨日の「明日」が今日になる。新しく見えた明日は知らせない
TEST(Req011_Review, NextDayKeepsWhatWasTomorrow) {
    auto p = plan(k28);
    p.people[0].days = {{{B, H}, {X, X}, {H, H}}};  // 12/28 の夕は、27 日には X だった
    p.people[1].days = {{{B, H}, {B, B}, {H, H}}};
    const auto r = review(confirmed_plan(), p, at(k28, 0, 5));
    EXPECT_EQ(r.changes, (std::vector<Change>{{1, "父", 0, true, X, H}}));
    EXPECT_EQ(encode_confirmed(r.confirmed), "v1 2026-12-28 1:3111 2:3233");
    // 2 日以上止まっていたら、比べるものがない
    EXPECT_TRUE(review(confirmed_plan(), plan(year{2026} / 12 / 29), at(year{2026} / 12 / 29, 8)).changes.empty());
}

TEST(Req011_Review, PeopleComeAndGoSilently) {
    auto p = plan();
    p.people.erase(p.people.begin());
    p.people.push_back({9, "花子", {{{H, H}, {H, H}, {H, H}}}});
    p.people[0].name = "太郎さん";  // 名前だけ変わっても、変更ではない
    const auto r = review(confirmed_plan(), p, at(k27, 8));
    EXPECT_TRUE(r.changes.empty());
    EXPECT_EQ(encode_confirmed(r.confirmed), "v1 2026-12-27 2:2232 9:2222");
}

// データが欠けても、前に確認したものを忘れない
TEST(Req011_Review, UnknownKeepsWhatWasConfirmed) {
    auto p = plan();
    p.people[0].days[1] = {U, U};
    const auto r = review(confirmed_plan(), p, at(k27, 8));
    EXPECT_TRUE(r.changes.empty());
    EXPECT_EQ(r.confirmed, confirmed_plan());
}

TEST(Req011_Saved, RoundTripAndRejectsBroken) {
    const auto c = confirmed_plan();
    EXPECT_EQ(decode_confirmed(encode_confirmed(c)), c);
    EXPECT_EQ(decode_confirmed("v1 2026-12-27"), (Confirmed{k27, {}}));
    for (const char* s : {"", "v1", "v2 2026-12-27", "v1 2026-02-30", "v1 2026-12-27 ", "v1 2026-12-27 1", "v1 2026-12-27 1:321",
                          "v1 2026-12-27 1:3214", "v1 2026-12-27 1:32123", "v1 2026-12-27 x:3212", "v1 2026-12-27 -1:3212",
                          "v1 2026-12-27 1:3212x", "v1 2026-12-27  1:3212", "v1 2026-12-27 99999999999:3212"})
        EXPECT_FALSE(decode_confirmed(s)) << s;
}
