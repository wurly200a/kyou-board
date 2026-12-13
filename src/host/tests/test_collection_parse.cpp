#include <gtest/gtest.h>

#include <fstream>
#include <sstream>
#include <string>
#include <vector>

#include "kyou/collection.hpp"
#include "kyou/rules_data.hpp"

using namespace std::chrono;
using kyou::collection::Date;
using kyou::collection::parse_schedule;
using Codes = std::vector<std::string>;

namespace {

constexpr Date ymd(int y, unsigned m, unsigned d) { return Date{year{y}, month{m}, day{d}}; }

std::string read_file(const std::string& path) {
    std::ifstream f(path);
    std::stringstream ss;
    ss << f.rdbuf();
    return ss.str();
}

// 誤りの (行, 理由の先頭) を並べる
std::vector<std::pair<int, std::string>> errors_of(const std::string& text) {
    std::vector<std::pair<int, std::string>> out;
    for (const auto& e : parse_schedule(text).errors) out.emplace_back(e.line, e.message);
    return out;
}

}  // namespace

// REQ-004: ルールはコードではなくデータ。リポジトリの src/rules/default.rules を読み、年末年始の品目を求める
TEST(Req004_RulesFile, DefaultRulesAroundNewYear) {
    const std::string text = read_file(KYOU_RULES_DIR "/default.rules");
    ASSERT_FALSE(text.empty());
    const auto r = parse_schedule(text);
    for (const auto& e : r.errors) ADD_FAILURE() << "line " << e.line << ": " << e.message;
    ASSERT_TRUE(r.ok());
    const auto& s = r.schedule;
    ASSERT_EQ(s.items.size(), 4u);
    EXPECT_EQ(s.items[0].code, "K");
    EXPECT_EQ(s.items[0].name, "可燃ごみ");

    const std::vector<std::pair<Date, Codes>> expected = {
        {ymd(2026, 12, 15), {"K"}},      {ymd(2026, 12, 16), {}},         {ymd(2026, 12, 17), {"S", "E"}},
        {ymd(2026, 12, 18), {"K"}},      {ymd(2026, 12, 24), {"S", "F"}}, {ymd(2026, 12, 25), {"K"}},
        {ymd(2026, 12, 29), {"K"}},      {ymd(2026, 12, 31), {}},         {ymd(2027, 1, 1), {}},
        {ymd(2027, 1, 5), {"K"}},        {ymd(2027, 1, 7), {"S", "F"}},   {ymd(2027, 1, 14), {"S", "E"}},
    };
    for (const auto& [date, codes] : expected)
        EXPECT_EQ(kyou::collection::items_on(s, date), codes) << sys_days{date}.time_since_epoch().count();
    EXPECT_EQ(kyou::collection::next_collection(s, "E", ymd(2026, 12, 18)), ymd(2027, 1, 14));
}

TEST(Req004_RulesText, AllKindsOfLines) {
    const auto r = parse_schedule(
        "# comment\n"
        "\n"
        "item X びん・缶   # trailing comment\r\n"
        "item Y ペット ボトル\n"
        "X nth 2 4 wed\n"
        "Y weekly mon  thu\n"
        "Y every 3 weeks from 2027-01-04\n"
        "skip 2026-12-23 X\n"
        "add 2026-12-24 X Y\n");
    ASSERT_TRUE(r.ok()) << r.errors.front().line << ": " << r.errors.front().message;
    const auto& s = r.schedule;
    ASSERT_EQ(s.items.size(), 2u);
    EXPECT_EQ(s.items[0].name, "びん・缶");
    EXPECT_EQ(s.items[1].name, "ペット ボトル");  // 名前は空白を含んでよい
    EXPECT_EQ(s.rules.size(), 3u);
    EXPECT_EQ(kyou::collection::items_on(s, ymd(2026, 12, 9)), (Codes{"X"}));    // 第 2 水曜
    EXPECT_EQ(kyou::collection::items_on(s, ymd(2026, 12, 23)), (Codes{}));      // 第 4 水曜だが skip
    EXPECT_EQ(kyou::collection::items_on(s, ymd(2026, 12, 24)), (Codes{"X", "Y"}));  // add(木曜の Y と重なる)
    EXPECT_EQ(kyou::collection::items_on(s, ymd(2027, 1, 25)), (Codes{"Y"}));    // 3 週後の月曜
}

TEST(Req004_RulesText, ReportsErrorsWithLineNumbers) {
    const auto errs = errors_of(
        "item K 可燃ごみ\n"
        "K weekly tue fryday\n"           // 2: 曜日の綴り
        "Z weekly mon\n"                  // 3: 宣言していない品目
        "K nth 6 wed\n"                   // 4: n の範囲
        "K every 2 weeks from 2026-02-30\n"  // 5: 存在しない日付
        "K every 0 weeks from 2026-12-17\n"  // 6: 0 週
        "skip 2026/12/31\n"               // 7: 日付の形
        "add 2026-12-31\n"                // 8: add に品目がない
        "item K 重複\n"                    // 9: 品目の重複
        "hello world\n"                   // 10: 知らない行
        "K weekly\n");                    // 11: 曜日がない
    std::vector<int> lines;
    for (const auto& [line, msg] : errs) lines.push_back(line);
    EXPECT_EQ(lines, (std::vector<int>{2, 3, 4, 5, 6, 7, 8, 9, 10, 11}));
    EXPECT_NE(errs[0].second.find("fryday"), std::string::npos);
    EXPECT_NE(errs[1].second.find("unknown item 'Z'"), std::string::npos);
}

TEST(Req004_RulesText, ItemMustBeDeclaredBeforeUse) {
    const auto errs = errors_of("K weekly tue\nitem K 可燃ごみ\nskip 2026-12-31 E\n");
    ASSERT_EQ(errs.size(), 2u);
    EXPECT_EQ(errs[0].first, 1);
    EXPECT_EQ(errs[1].first, 3);
}

TEST(Req004_RulesText, EmptyTextIsAnEmptySchedule) {
    const auto r = parse_schedule("");
    EXPECT_TRUE(r.ok());
    EXPECT_TRUE(r.schedule.items.empty());
}

// 表示名とアイコン(ADR-0026)
TEST(Req001_RulesItemDisplay, ShortNameAndIcon) {
    const auto r = parse_schedule(
        "item K 可燃ごみ short=可燃 icon=fire\n"
        "item E 剪定 枝木 icon=branch\n"   // 名前は空白を含んでよい。short= を省けば先頭 2 文字
        "item X びん\n");                  // どちらも省く
    ASSERT_TRUE(r.ok()) << r.errors.front().message;
    const auto& it = r.schedule.items;
    ASSERT_EQ(it.size(), 3u);
    EXPECT_EQ(it[0].name, "可燃ごみ");
    EXPECT_EQ(it[0].short_name, "可燃");
    EXPECT_EQ(it[0].icon, "fire");
    EXPECT_EQ(it[1].name, "剪定 枝木");
    EXPECT_EQ(it[1].short_name, "剪定");
    EXPECT_EQ(it[1].icon, "branch");
    EXPECT_EQ(it[2].short_name, "びん");
    EXPECT_EQ(it[2].icon, "");
}

TEST(Req001_RulesItemDisplay, ReportsBadOptions) {
    const auto errs = errors_of(
        "item K 可燃ごみ icon=flame\n"   // 1: 知らないアイコン
        "item S 資源ごみ color=red\n"    // 2: 知らない key
        "item F 不燃ごみ short=\n");     // 3: 値が空
    std::vector<int> lines;
    for (const auto& [line, msg] : errs) lines.push_back(line);
    EXPECT_EQ(lines, (std::vector<int>{1, 2, 3}));
    EXPECT_NE(errs[0].second.find("unknown icon 'flame'"), std::string::npos);
}

// ルールのデータはビルド時に埋め込まれ、リポジトリのファイルと同じ(ADR-0026)
TEST(Req001_RulesEmbedded, SameAsTheFileAndValid) {
    EXPECT_EQ(std::string(kyou::default_rules_text()), read_file(KYOU_RULES_DIR "/default.rules"));
    const auto r = parse_schedule(kyou::default_rules_text());
    ASSERT_TRUE(r.ok());
    ASSERT_EQ(r.schedule.items.size(), 4u);
    const std::vector<std::pair<std::string, std::string>> expected = {
        {"可燃", "fire"}, {"資源", "bottle"}, {"不燃", "bulb"}, {"枝木", "branch"}};
    for (std::size_t i = 0; i < expected.size(); i++) {
        EXPECT_EQ(r.schedule.items[i].short_name, expected[i].first);
        EXPECT_EQ(r.schedule.items[i].icon, expected[i].second);
    }
}

// 起動ログの行(3 ターゲットで同じ形。phase08a Step 0 の決めること 5)
TEST(Req001_RulesLog, CountsAndErrors) {
    EXPECT_EQ(kyou::collection::rules_log_lines(parse_schedule(kyou::default_rules_text())),
              (std::vector<std::string>{"kyou-board rules: 4 items, 4 rules, 2 exceptions"}));
    const auto lines = kyou::collection::rules_log_lines(parse_schedule("item K 可燃ごみ\nK weekly tueday\n"));
    ASSERT_EQ(lines.size(), 1u);
    EXPECT_EQ(lines[0].rfind("kyou-board rules: error line 2: unknown weekday 'tueday'", 0), 0u) << lines[0];
}
