// 設定画面とやり取りする、ゴミの日の表と時刻の JSON と、その保存(REQ-015、phase13 Step 3)。地域と日付は架空
#include <gtest/gtest.h>

#include <map>

#include "kyou/garbage_page.hpp"
#include "kyou/json_depth.hpp"

using namespace std::chrono;
using namespace kyou::garbage_page;
using namespace kyou::reminder;
using kyou::collection::check_table;

namespace {

struct MapStorage : kyou::Storage {
    std::map<std::string, std::string, std::less<>> values;
    bool broken = false;
    std::optional<std::string> read(std::string_view key) override {
        const auto it = values.find(key);
        return it == values.end() ? std::nullopt : std::optional(it->second);
    }
    bool write(std::string_view key, std::string_view value) override {
        if (!broken) values[std::string(key)] = value;
        return !broken;
    }
};

const std::string kYear = "period 2027-04-01 2028-03-31\nitem A 可燃\nA weekly fri\n";
const std::string kNext = "period 2028-04-01 2029-03-31\nitem A 可燃\nA weekly mon\n";
const std::string kHours = R"({"evening":{"on":true,"from":"20:00"},"morning":{"on":false,"from":"06:00","until":"09:00"}})";

bool all_shown(const std::string&) { return true; }

}  // namespace

TEST(Req015_Page, StateHasTheTablesHoursAndToday) {
    EXPECT_EQ(state_json({"item A \"x\"\n", ""}, {1200, 360, 540, true, false}, 2027y / 4 / 1),
              R"({"today":"2027-04-01","table":"item A \"x\"\n","next":"","hours":)" + kHours + "}");
    EXPECT_NE(state_json({}, {}, std::nullopt).find(R"({"today":"","table":"","next":"")"), std::string::npos);
}

TEST(Req015_Page, ChangeNeedsBothTablesOrHours) {
    const auto both = parse_change(R"({"table":"a\nb","next":"","hours":)" + kHours + "}");
    ASSERT_TRUE(both);
    EXPECT_EQ(both->tables, (SavedTables{"a\nb", ""}));
    EXPECT_EQ(both->hours, (Hours{1200, 360, 540, true, false}));
    const auto hours = parse_change(R"({"hours":)" + kHours + "}");
    ASSERT_TRUE(hours);
    EXPECT_FALSE(hours->tables);
    for (const char* bad : {"", "{}", "[]", R"({"table":"a"})", R"({"next":"a"})", R"({"table":1,"next":""})", R"({"table":"a","next":null})",
                            "{\"table\":\"\x83\x5c\",\"next\":\"\"}", R"({"hours":{}})", R"({"hours":null})", R"({"table":"a","next":"","hours":1})",
                            R"({"hours":{"evening":{"on":true,"from":"20:15"},"morning":{"on":true,"from":"06:00","until":"09:00"}}})",
                            R"({"hours":{"evening":{"on":1,"from":"20:00"},"morning":{"on":true,"from":"06:00","until":"09:00"}}})"})
        EXPECT_FALSE(parse_change(bad)) << bad;
    EXPECT_EQ(parse_check(R"({"table":"a"})"), "a");
    EXPECT_FALSE(parse_check(R"({"table":1})"));
}

TEST(Req015_Page, CheckListsTheYear) {
    const auto check = check_table("period 2027-04-01 2027-04-10\nitem A 可燃\nitem \"B 資源\nitem C 髙\nA weekly fri\n\"B nth 1 fri\n"
                                   "skip 2027-04-09\nadd 2027-04-10 A\nskip 2027-05-01\n");
    const std::string want = R"({"errors":[],"warnings":[{"kind":"no-collection","item":"C"},{"kind":"outside-period","date":"2027-05-01"},)"
                             R"({"kind":"no-glyph","item":"C"}],"days":[["2027-04-02",3,false],["2027-04-09",0,true],["2027-04-10",1,true]]})";
    EXPECT_EQ(check_json(check, [](const std::string& s) { return s != "髙"; }), want);
}

TEST(Req015_Page, CheckPointsToTheLine) {
    const std::string want = R"j({"errors":[{"line":3,"message":"unknown weekday 'fry' (use sun mon tue wed thu fri sat)"}],"warnings":[],"days":[]})j";
    EXPECT_EQ(check_json(check_table("period 2027-04-01 2028-03-31\nitem A 可燃\nA weekly fry\n"), all_shown), want);
}

// 上限いっぱいの誤りや入れ子で、本体のメモリやスタックを使い切らない
TEST(Req015_Page, HostileInputIsCutShort) {
    std::string wrong;
    for (int i = 0; i < 1900; i++) wrong += "x\n";
    EXPECT_EQ(check_table(wrong).errors.size(), kyou::collection::kMaxErrors);
    const auto twice = kyou::collection::parse_schedule("item A 可燃\nadd 2027-04-10 A A\n");
    ASSERT_EQ(twice.errors.size(), 1u);
    EXPECT_EQ(twice.errors[0].message, "item 'A' is given twice");

    EXPECT_TRUE(kyou::shallow_json(R"({"a":[1,{"b":"[[[[[[[[[[\\\"[[[["}],"c":[[]]})"));
    EXPECT_TRUE(kyou::shallow_json("[[[[[[[[]]]]]]]]"));
    EXPECT_FALSE(kyou::shallow_json("[[[[[[[[["));
    EXPECT_FALSE(kyou::shallow_json(R"({"\"":[{"a":[{"a":[{"a":[{)"));
}

TEST(Req015_Save, WritesWhatTheDeviceLoads) {
    MapStorage s;
    const Hours hours{1140, 300, 480, true, false};
    ASSERT_EQ(save(&s, {SavedTables{kYear, kNext}, hours}), SaveError::None);
    EXPECT_EQ(read_tables(&s, 2028y / 3 / 31), (SavedTables{kYear, kNext}));
    EXPECT_EQ(read_hours(&s), hours);
    const auto loaded = load_settings(&s, {});
    EXPECT_EQ(loaded.settings.state, Settings::State::Ready);
    EXPECT_EQ(loaded.settings.hours, hours);
    EXPECT_TRUE(loaded.settings.tables.moved_to_next(2028y / 4 / 1));

    // 時刻だけの変更は、表を変えない。次の表をなくす変更
    ASSERT_EQ(save(&s, {std::nullopt, Hours{}}), SaveError::None);
    EXPECT_EQ(read_tables(&s, std::nullopt), (SavedTables{kYear, kNext}));
    ASSERT_EQ(save(&s, {SavedTables{kYear, ""}, std::nullopt}), SaveError::None);
    EXPECT_EQ(read_tables(&s, std::nullopt), (SavedTables{kYear, ""}));
    EXPECT_FALSE(load_settings(&s, {}).settings.tables.moved_to_next(2028y / 4 / 1));
    for (const auto& line : load_settings(&s, {}).log) EXPECT_EQ(line.find("next"), std::string::npos) << line;
}

// 次の表が始まったら、それを今の表として直す
TEST(Req015_Save, NextTableBecomesTheCurrentOne) {
    MapStorage s;
    ASSERT_EQ(save(&s, {SavedTables{kYear, kNext}, std::nullopt}), SaveError::None);
    EXPECT_EQ(read_tables(&s, 2028y / 4 / 1), (SavedTables{kNext, ""}));
    EXPECT_EQ(read_tables(nullptr, 2028y / 4 / 1), SavedTables{});
}

TEST(Req015_Save, RefusesWithoutWritingAnything) {
    MapStorage s;
    EXPECT_EQ(save(&s, {SavedTables{"", ""}, Hours{}}), SaveError::Table);
    EXPECT_EQ(save(&s, {SavedTables{"item A 可燃\nA weekly fri\n", ""}, Hours{}}), SaveError::Table);  // 期間がない
    EXPECT_EQ(save(&s, {SavedTables{kYear, "x"}, Hours{}}), SaveError::Next);
    EXPECT_EQ(save(&s, {SavedTables{kNext, kYear}, Hours{}}), SaveError::Order);
    EXPECT_EQ(save(&s, {SavedTables{kYear, kYear}, Hours{}}), SaveError::Order);
    EXPECT_TRUE(s.values.empty());
    s.broken = true;
    EXPECT_EQ(save(&s, {SavedTables{kYear, ""}, std::nullopt}), SaveError::Storage);
    EXPECT_EQ(save(nullptr, {std::nullopt, Hours{}}), SaveError::Storage);
    EXPECT_EQ(error_code(SaveError::Order), "order");
    EXPECT_EQ(error_code(SaveError::None), "");
}
