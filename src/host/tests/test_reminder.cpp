#include <gtest/gtest.h>

#include "kyou/clock.hpp"
#include "kyou/collection.hpp"
#include "kyou/reminder.hpp"
#include "kyou/rules_data.hpp"

using namespace std::chrono;
using kyou::reminder::DayView;
using kyou::reminder::Icon;
using kyou::reminder::ItemView;
using kyou::reminder::make_view;

namespace {

// JST の日時を UTC の sys_seconds にする
sys_seconds jst(int y, unsigned m, unsigned d, int h, int min, int s = 0) {
    return sys_days{year{y} / m / d} + hours{h} + minutes{min} + seconds{s} - kyou::kJstOffset;
}

const kyou::collection::ParseResult& area() {
    static const auto r = kyou::collection::parse_schedule(kyou::default_rules_text());
    return r;
}

const ItemView kK{"可燃", Icon::Fire}, kS{"資源", Icon::Bottle}, kF{"不燃", Icon::Bulb}, kE{"枝木", Icon::Branch};

}  // namespace

// REQ-001: 今日・明日の品目(なければ空 = 画面は「なし」)。sim-test の固定の時刻(phase08a Step 0 の決めること 6)
TEST(Req001_View, TodayAndTomorrow) {
    const auto v = make_view(area(), jst(2026, 12, 16, 15, 0));
    EXPECT_EQ(v.header, "12/16(水) 15:00");
    EXPECT_TRUE(v.show_days);
    EXPECT_EQ(v.message, "");
    EXPECT_EQ(v.today, DayView{});
    EXPECT_EQ(v.tomorrow, (DayView{{kS, kE}}));
    EXPECT_EQ(v.note, "次の可燃 12/18(金)");  // 今日・明日に出ていない品目で、いちばん近いもの
}

// REQ-001: 日付が変わると中身が変わる(JST の 0:00)
TEST(Req001_View, ChangesAtMidnightJst) {
    const auto before = make_view(area(), jst(2026, 12, 16, 23, 59, 59));
    const auto after = make_view(area(), jst(2026, 12, 17, 0, 0, 0));
    EXPECT_EQ(before.header, "12/16(水) 23:59");
    EXPECT_EQ(after.header, "12/17(木) 00:00");
    EXPECT_EQ(before.tomorrow, after.today);
    EXPECT_EQ(after.today, (DayView{{kS, kE}}));
    EXPECT_EQ(after.tomorrow, (DayView{{kK}}));
    EXPECT_NE(before, after);
    // 同じ分の中では同じ(描き直さない)
    EXPECT_EQ(make_view(area(), jst(2026, 12, 16, 15, 0, 1)), make_view(area(), jst(2026, 12, 16, 15, 0, 59)));
}

TEST(Req001_View, Unsynced) {
    const auto v = make_view(area(), std::nullopt);
    EXPECT_EQ(v.header, "--/--(-) --:--");
    EXPECT_FALSE(v.show_days);
    EXPECT_EQ(v.message, "時刻を合わせています");
    EXPECT_EQ(v.note, "Wi-Fi を確かめて");
}

TEST(Req001_View, RulesError) {
    const auto bad = kyou::collection::parse_schedule("item K 可燃ごみ\nK weekly tueday\n");
    ASSERT_FALSE(bad.ok());
    const auto v = make_view(bad, jst(2026, 12, 15, 12, 0));
    EXPECT_EQ(v.header, "12/15(火) 12:00");
    EXPECT_FALSE(v.show_days);
    EXPECT_EQ(v.message, "ルールに誤り");
    EXPECT_EQ(v.today, DayView{});
}

// 年末年始の休み(skip)と、1 桁の月日・時刻の形
TEST(Req001_View, NewYearHolidaysAndFormat) {
    const auto v = make_view(area(), jst(2026, 12, 31, 6, 5));
    EXPECT_EQ(v.header, "12/31(木) 06:05");
    EXPECT_EQ(v.today, DayView{});     // 本来は S E
    EXPECT_EQ(v.tomorrow, DayView{});  // 本来は K
    EXPECT_EQ(v.note, "次の可燃 1/5(火)");
    const auto w = make_view(area(), jst(2027, 1, 6, 9, 0));
    EXPECT_EQ(w.header, "1/6(水) 09:00");
    EXPECT_EQ(w.tomorrow, (DayView{{kS, kF}}));  // 休みの日も数えて交互が続く
}

// 3 品目以上も全部返す(画面がアイコンだけにする)。アイコンなし・表示名の省略
TEST(Req001_View, ManyItemsAndDefaults) {
    const auto r = kyou::collection::parse_schedule(
        "item A びん・缶 icon=bottle\nitem B 古紙\nitem C 金属 icon=bulb\n"
        "A weekly mon\nB weekly mon\nC weekly mon\n");
    ASSERT_TRUE(r.ok());
    const auto v = make_view(r, jst(2026, 12, 14, 12, 0));  // 月(知らせのない時刻)
    ASSERT_EQ(v.today.items.size(), 3u);
    EXPECT_EQ(v.today.items[0], (ItemView{"びん", Icon::Bottle}));
    EXPECT_EQ(v.today.items[1], (ItemView{"古紙", Icon::None}));
    EXPECT_EQ(v.note, "");  // 今日・明日に出ていない品目がない
}

TEST(Req001_View, IconNames) {
    EXPECT_EQ(kyou::reminder::icon_from_name("fire"), Icon::Fire);
    EXPECT_EQ(kyou::reminder::icon_from_name("branch"), Icon::Branch);
    EXPECT_EQ(kyou::reminder::icon_from_name(""), Icon::None);
    for (auto name : kyou::collection::kIconNames) EXPECT_NE(kyou::reminder::icon_from_name(name), Icon::None) << name;
}
