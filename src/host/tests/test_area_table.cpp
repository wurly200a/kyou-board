#include <gtest/gtest.h>

#include <string>
#include <vector>

#include "kyou/area_table.hpp"

using namespace std::chrono;
using namespace kyou::collection;
using Codes = std::vector<std::string>;

namespace {

constexpr Date ymd(int y, unsigned m, unsigned d) { return Date{year{y}, month{m}, day{d}}; }

Schedule parse(const std::string& text) {
    const auto r = parse_schedule(text);
    for (const auto& e : r.errors) ADD_FAILURE() << "line " << e.line << ": " << e.message;
    return r.schedule;
}

// from から until までの、品目 code の収集日("M/D")
Codes dates(const Schedule& s, const std::string& code, Date from, Date until) {
    Codes out;
    for (sys_days d{from}; d <= sys_days{until}; d += days{1}) {
        const Date x{d};
        for (const auto& c : items_on(s, x))
            if (c == code) out.push_back(std::to_string(unsigned(x.month())) + "/" + std::to_string(unsigned(x.day())));
    }
    return out;
}

std::string first_error(const std::string& text) {
    const auto r = parse_schedule(text);
    return r.errors.empty() ? "" : r.errors[0].message;
}

const std::string kTable = "period 2027-04-01 2028-03-31\nitem A 可燃\nitem B 資源\nA weekly tue fri\nB nth 1 3 mon\n";

}  // namespace

// REQ-015: 調べた自治体にあった形(docs/results/phase13.md)。地域の名前は出さず、形だけを写す

// 途中で週がずれる 4 週ごと: 年末年始をはさんで基準の日が変わる
TEST(Req015_Shapes, EveryFourWeeksShiftedAfterNewYear) {
    const auto s = parse("item N 不燃\n"
                         "N every 4 weeks from 2026-09-14 until=2026-12-31\n"
                         "N every 4 weeks from 2027-01-11 from=2027-01-01\n");
    EXPECT_EQ(dates(s, "N", ymd(2026, 9, 1), ymd(2027, 2, 28)), (Codes{"9/14", "10/12", "11/9", "12/7", "1/11", "2/8"}));
}

// 季節だけ(年をまたぐ月の並びも同じ書き方)
TEST(Req015_Shapes, OnlyInSomeMonths) {
    const auto s = parse("item G 枝葉\nitem P 剪定\nG every 4 weeks from 2026-09-28 months=5,6,7,8,9,10,11,12\nP nth 1 wed months=11,12,1\n");
    EXPECT_EQ(dates(s, "G", ymd(2026, 9, 1), ymd(2027, 5, 31)), (Codes{"9/28", "10/26", "11/23", "12/21", "5/10"}));
    EXPECT_EQ(dates(s, "P", ymd(2026, 10, 1), ymd(2027, 3, 31)), (Codes{"11/4", "12/2", "1/6"}));
}

// 隔月の第 4 曜日
TEST(Req015_Shapes, EveryOtherMonth) {
    const auto s = parse("item C 布類\nC nth 4 mon months=4,6,8,10,12,2\n");
    EXPECT_EQ(dates(s, "C", ymd(2027, 4, 1), ymd(2027, 9, 30)), (Codes{"4/26", "6/28", "8/23"}));
}

// 1 月だけ第 1・3 が第 3・5 に変わる
TEST(Req015_Shapes, DifferentWeeksInJanuary) {
    const auto s = parse("item R 資源\nR nth 1 3 fri months=4,5,6,7,8,9,10,11,12,2,3\nR nth 3 5 fri months=1\n");
    EXPECT_EQ(dates(s, "R", ymd(2026, 12, 1), ymd(2027, 2, 28)), (Codes{"12/4", "12/18", "1/15", "1/29", "2/5", "2/19"}));
}

// 夏だけ回数が増える、決まりのない日付
TEST(Req015_Shapes, MoreInSummerAndPlainDates) {
    const auto s = parse("item T 容器\nitem X 粗大\nT nth 2 4 tue\nT nth 3 tue months=7,8,9\nadd 2027-05-19 X\nadd 2027-10-06 X\n");
    EXPECT_EQ(dates(s, "T", ymd(2027, 6, 1), ymd(2027, 7, 31)), (Codes{"6/8", "6/22", "7/13", "7/20", "7/27"}));
    EXPECT_EQ(dates(s, "X", ymd(2027, 4, 1), ymd(2028, 3, 31)), (Codes{"5/19", "10/6"}));
}

TEST(Req015_Conditions, BothEndsAreIncluded) {
    const auto s = parse("item A 可燃\nA weekly tue until=2027-04-13 from=2027-04-06\n");
    EXPECT_EQ(dates(s, "A", ymd(2027, 3, 1), ymd(2027, 5, 31)), (Codes{"4/6", "4/13"}));
}

TEST(Req015_Conditions, ReportsBadOnes) {
    const std::string a = "item A 可燃\nA weekly tue ";
    for (const char* bad : {"months=0", "months=13", "months=", "months=5,", "months=may"})
        EXPECT_NE(first_error(a + bad).find("bad months"), std::string::npos) << bad;
    EXPECT_NE(first_error(a + "from=2027-02-30").find("bad date"), std::string::npos);
    EXPECT_NE(first_error(a + "weeks=2").find("unknown option"), std::string::npos);
    EXPECT_NE(first_error(a + "months=5 months=6").find("twice"), std::string::npos);
    EXPECT_NE(first_error(a + "from=2027-05-01 until=2027-04-01").find("before"), std::string::npos);
    EXPECT_NE(first_error("item A 可燃\nA weekly months=5").find("no weekday"), std::string::npos);
}

TEST(Req015_Period, ReportsBadOnes) {
    EXPECT_EQ(parse(kTable).period->until, ymd(2028, 3, 31));
    EXPECT_NE(first_error("period 2027-04-01").find("two dates"), std::string::npos);
    EXPECT_NE(first_error("period 2027-04-01 2028-02-30").find("'2028-02-30'"), std::string::npos);
    EXPECT_NE(first_error("period 2027-04-01 2027-03-31").find("before"), std::string::npos);
    EXPECT_NE(first_error(kTable + "period 2027-04-01 2028-03-31").find("twice"), std::string::npos);
    EXPECT_NE(first_error("item period 可燃").find("cannot be"), std::string::npos);
}

TEST(Req015_CheckTable, AcceptsAYear) {
    const auto c = check_table(kTable + "skip 2027-12-31\n");
    EXPECT_TRUE(c.ok());
    EXPECT_TRUE(c.warnings.empty());
}

TEST(Req015_CheckTable, RefusesWhatCannotBeSaved) {
    const auto error = [](const std::string& text) {
        const auto c = check_table(text);
        return c.errors.empty() ? std::string() : std::to_string(c.errors[0].line) + " " + c.errors[0].message;
    };
    EXPECT_EQ(error(""), "0 no items");
    EXPECT_EQ(error("item A 可燃\nA weekly tue\n"), "0 no period");
    EXPECT_EQ(error("item A 可燃\nA weekly tueday\n").substr(0, 17), "2 unknown weekday");
    EXPECT_EQ(error("period 2027-01-01 2028-05-15\nitem A 可燃\n"), "0 the period is too long (up to 500 days)");
    EXPECT_EQ(error("period 2027-01-01 2028-05-15\n"), "0 no items");
    EXPECT_TRUE(check_table("period 2027-01-01 2028-05-14\nitem A 可燃\nA weekly tue\n").ok());

    std::string items = kTable;
    for (char c = 'C'; c <= 'L'; c++) items += std::string("item ") + c + " 品目\n";
    EXPECT_TRUE(check_table(items).ok());  // 12
    EXPECT_EQ(error(items + "item M 品目\n"), "0 too many items (up to 12)");

    std::string big = kTable;
    big += "#" + std::string(kMaxTableBytes - big.size() - 1, 'x');
    EXPECT_TRUE(check_table(big).ok());
    EXPECT_EQ(error(big + "x"), "0 too large: 3901 bytes (up to 3900)");
}

TEST(Req015_CheckTable, WarnsWithoutRefusing) {
    const auto c = check_table(kTable + "item Z 粗大\nskip 2027-03-31\nadd 2028-04-01 A\n");
    ASSERT_TRUE(c.ok());
    ASSERT_EQ(c.warnings.size(), 3u);
    EXPECT_EQ(c.warnings[0].kind, Warning::Kind::NoCollection);
    EXPECT_EQ(c.warnings[0].item, "Z");
    EXPECT_EQ(c.warnings[1].kind, Warning::Kind::OutsidePeriod);
    EXPECT_EQ(c.warnings[1].date, ymd(2027, 3, 31));
    EXPECT_EQ(c.warnings[2].date, ymd(2028, 4, 1));
}

// 一覧: 収集のある日と、いつもと違う日。休みになった日も並ぶ
TEST(Req015_ListDays, MarksChangedDays) {
    const auto days = list_days(parse("period 2027-05-01 2027-05-11\nitem A 可燃\nitem B 不燃\nA weekly tue fri\nB nth 1 mon\n"
                                      "skip 2027-05-03 B\nadd 2027-05-10 B\nskip 2027-05-05\n"));
    std::vector<std::string> got;
    for (const auto& d : days) {
        std::string line = std::to_string(unsigned(d.date.day())) + (d.changed ? "*" : "");
        if (d.items & 1) line += " A";
        if (d.items & 2) line += " B";
        got.push_back(line);
    }
    // 5/5 はもともと収集がないので、休みを入れても変わらない
    EXPECT_EQ(got, (Codes{"3*", "4 A", "7 A", "10* B", "11 A"}));
    EXPECT_TRUE(list_days(parse("item A 可燃\nA weekly tue\n")).empty());
}

// 次の年の表: 始まりの日に切り替わる
TEST(Req015_Tables, SwitchesOnTheFirstDayOfTheNext) {
    const Tables t(parse(kTable), parse("period 2028-04-01 2029-03-31\nitem A 可燃\nA weekly mon\n"));
    EXPECT_EQ(items_on(t.on(ymd(2028, 3, 31)), ymd(2028, 3, 31)), (Codes{"A"}));  // 金
    EXPECT_EQ(items_on(t.on(ymd(2028, 4, 3)), ymd(2028, 4, 3)), (Codes{"A"}));    // 月。前の表なら B
    EXPECT_FALSE(t.moved_to_next(ymd(2028, 3, 31)));
    EXPECT_TRUE(t.moved_to_next(ymd(2028, 4, 1)));
    EXPECT_FALSE(t.next_needed(ymd(2028, 3, 31)));                       // 次の表がある
    EXPECT_EQ(t.next_needed(ymd(2029, 3, 31)), ymd(2029, 4, 1));  // 次の表の終わりが近い
}

// 期限を過ぎても、同じ曜日で続ける。30 日前から次の表を促す
TEST(Req015_Tables, KeepsGoingAfterTheEnd) {
    const Tables t(parse(kTable));
    EXPECT_EQ(items_on(t.on(ymd(2028, 4, 4)), ymd(2028, 4, 4)), (Codes{"A"}));
    EXPECT_FALSE(t.next_needed(ymd(2028, 3, 1)));
    EXPECT_EQ(t.next_needed(ymd(2028, 3, 2)), ymd(2028, 4, 1));
    EXPECT_EQ(t.next_needed(ymd(2028, 6, 1)), ymd(2028, 4, 1));
    EXPECT_FALSE(Tables(parse("item A 可燃\nA weekly tue\n")).next_needed(ymd(2028, 6, 1)));  // 期限なし
}
