// 初期設定のページとやり取りする JSON(REQ-012。phase12a Step 2)。値はすべて架空
#include <gtest/gtest.h>

#include "kyou/wifi_page.hpp"

using namespace kyou::wifi;

TEST(Req012_Page, ListIsSortedUniqueAndPrintable) {
    const auto list = tidy({{"weak", -80, true}, {"", -10, true}, {"home", -70, false}, {"\x83\x5c", -20, true},
                            {"home", -50, true}, {"例のWi-Fi", -60, true}, {"weak", -90, false}, {"\xed\xa0\x80", -5, true}});
    EXPECT_EQ(list, (std::vector<Seen>{{"home", -50, true}, {"例のWi-Fi", -60, true}, {"weak", -80, true}}));
    // 強いほうが対応していない方式でも、同じ名前に対応しているものがあれば選べる
    EXPECT_EQ(tidy({{"mixed", -40, false}, {"mixed", -70, true}}), (std::vector<Seen>{{"mixed", -40, true}}));
    std::vector<Seen> many;
    for (int i = 0; i < 40; i++) many.push_back({"n" + std::to_string(i), -i, true});
    EXPECT_EQ(tidy(many).size(), kMaxSeen);
}

TEST(Req012_Page, StateShowsFailureButNeverThePassword) {
    EXPECT_EQ(state_json({}, {}), R"({"networks":[]})");
    Settings failed;
    failed.state = Settings::State::Failed;
    failed.ssid = "a \"b\"";
    failed.failure = Failure::Password;
    EXPECT_EQ(state_json({{"home", -60, true}, {"mid", -75, true}, {"guest", -76, false}}, failed),
              R"({"networks":[{"ssid":"home","level":3,"ok":true},{"ssid":"mid","level":2,"ok":true},{"ssid":"guest","level":1,"ok":false}],)"
              R"("failed":{"ssid":"a \"b\"","why":"password"}})");
    Settings trying;
    trying.state = Settings::State::Trying;
    trying.ssid = "home";
    trying.password = "secret-value";
    EXPECT_EQ(state_json({}, trying), R"({"networks":[]})");
}

TEST(Req012_Page, ReadsTheRequest) {
    const auto r = parse_request(R"({"ssid":"例の Wi-Fi","password":"a\"b\\c 12345","later":1})");
    ASSERT_TRUE(r);
    EXPECT_EQ(r->ssid, "例の Wi-Fi");
    EXPECT_EQ(r->password, "a\"b\\c 12345");
    for (const char* bad : {"", "x", "[]", "{}", R"({"ssid":"a"})", R"({"ssid":1,"password":"12345678"})", R"({"ssid":"a","password":null})"})
        EXPECT_FALSE(parse_request(bad)) << bad;
}

TEST(Req012_Page, EveryInputErrorHasACode) {
    EXPECT_EQ(error_code(InputError::None), "");
    for (const auto e : {InputError::SsidEmpty, InputError::SsidTooLong, InputError::SsidBad, InputError::PasswordLength, InputError::PasswordBad})
        EXPECT_FALSE(error_code(e).empty());
}
