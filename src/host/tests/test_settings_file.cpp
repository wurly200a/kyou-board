// 設定のファイルの書き出しと読み込み(REQ-018。phase13 Step 5)。地域と日付は架空
#include <gtest/gtest.h>

#include <map>

#include "kyou/settings_file.hpp"

using namespace kyou;
using namespace kyou::settings_file;
using features::Items;
using reminder::Hours;
using reminder::SavedTables;

namespace {

struct MapStorage : Storage {
    std::map<std::string, std::string, std::less<>> values;
    std::optional<std::string> read(std::string_view key) override {
        const auto it = values.find(key);
        return it == values.end() ? std::nullopt : std::optional(it->second);
    }
    bool write(std::string_view key, std::string_view value) override {
        values[std::string(key)] = value;
        return true;
    }
};

const std::string kYear = "period 2027-04-01 2028-03-31\nitem A びん・缶 short=資源\nA weekly fri\n";
const std::string kNext = "period 2028-04-01 2029-03-31\nitem A 可燃\nA weekly mon\n";
const Items kKnown{{"meals", true}, {"garbage", true}};
const Hours kHours{1140, 300, 480, true, false};

std::string file(const std::string& rest) { return R"({"kind":"kyou-board-settings","version":1)" + rest + "}"; }

}  // namespace

TEST(Req018_File, HoldsOnlyTheListedSettings) {
    EXPECT_EQ(export_json({"a\n", ""}, {}, {{"garbage", true}}),
              file(R"(,"table":"a\n","next":"","hours":{"evening":{"on":true,"from":"20:00"},"morning":{"on":true,"from":"06:00","until":"09:00"}},)"
                   R"("features":[{"id":"garbage","on":true}])"));
    // 表がなければ書かない(読み込んだとき、相手の表を消さない)
    EXPECT_EQ(export_json({}, {}, {}).find("table"), std::string::npos);
}

TEST(Req018_File, ImportRestoresTheSameSettings) {
    const Items items{{"garbage", true}, {"meals", false}};
    const auto text = export_json({kYear, kNext}, kHours, items);
    MapStorage s;
    ASSERT_EQ(save(&s, parse(text), kKnown), "");
    EXPECT_EQ(reminder::read_tables(&s, std::nullopt), (SavedTables{kYear, kNext}));
    EXPECT_EQ(reminder::read_hours(&s), kHours);
    EXPECT_EQ(features::load(&s), items);
    EXPECT_EQ(export_json(reminder::read_tables(&s, std::nullopt), reminder::read_hours(&s), *features::load(&s)), text);
}

TEST(Req018_File, LeavesOutWhatTheFileDoesNotHave) {
    MapStorage s;
    ASSERT_EQ(save(&s, parse(export_json({kYear, kNext}, kHours, {{"garbage", true}, {"meals", true}})), kKnown), "");
    const auto before = s.values;
    ASSERT_EQ(save(&s, parse(file(R"(,"later":{"x":[1]},"features":[{"id":"garbage","on":true},{"id":"meals","on":true}])")), kKnown), "");  // 知らない項目
    EXPECT_EQ(s.values, before);
    ASSERT_EQ(save(&s, parse(export_json({}, {}, {})), kKnown), "");
    EXPECT_EQ(reminder::read_tables(&s, std::nullopt), (SavedTables{kYear, kNext}));
}

// 使える機能が違う本体どうし(go-han をつないでいるか)
TEST(Req018_File, FeaturesOfAnotherDevice) {
    MapStorage s;
    const Items here{{"garbage", true}};
    ASSERT_EQ(save(&s, parse(file(R"(,"features":[{"id":"meals","on":false},{"id":"garbage","on":true},{"id":"a b=on c","on":true}])")), here), "");
    EXPECT_EQ(s.values["features"], "v1 garbage=on meals=off b=on c=on");
    // ここで使えるものが全部切れるなら、並びは変えない
    ASSERT_EQ(save(&s, parse(file(R"(,"features":[{"id":"meals","on":true},{"id":"garbage","on":false}])")), here), "");
    EXPECT_EQ(s.values["features"], "v1 garbage=on meals=off b=on c=on");
}

TEST(Req018_File, RefusesWithoutWriting) {
    MapStorage s;
    const auto refused = [&](const std::string& text) { return std::string(save(&s, parse(text), kKnown)); };
    std::string many = R"(,"features":[)";
    for (int i = 0; i < 17; i++) many += (i ? "," : "") + std::string(R"({"id":"x","on":true})");
    for (const std::string& bad : {std::string(""), std::string("x"), std::string("{}"), std::string("[]"), file(""), file(R"(,"later":1)"), file(R"(,"table":"a")"),
                                   file(R"(,"hours":1)"), file(R"(,"features":1)"), file(many + "]"), std::string(R"({"kind":"other","version":1,"features":[]})"),
                                   std::string(R"({"kind":"kyou-board-settings","version":"1","features":[]})"), export_json({kYear, ""}, {}, {}).substr(0, 80)})
        EXPECT_EQ(refused(bad), "file") << bad;
    EXPECT_EQ(refused(R"({"kind":"kyou-board-settings","version":2,"features":[]})"), "version");
    const std::string features = R"(,"features":[{"id":"garbage","on":true},{"id":"meals","on":true}])";
    EXPECT_EQ(refused(file(R"(,"table":"x","next":"")" + features)), "table");
    EXPECT_EQ(refused(export_json({kNext, kYear}, {}, kKnown)), "order");
    EXPECT_TRUE(s.values.empty());
    EXPECT_EQ(save(nullptr, parse(file(features)), kKnown), "storage");
}
