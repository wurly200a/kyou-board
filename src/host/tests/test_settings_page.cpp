// 設定画面とやり取りする JSON(REQ-008、REQ-014。phase12b Step 4)。値はすべて架空
#include <gtest/gtest.h>

#include "kyou/settings_page.hpp"

using namespace kyou::settings_page;
using kyou::features::Error;
using kyou::features::Items;

TEST(Req014_Page, StateListsFeaturesAndTheWifiName) {
    EXPECT_EQ(state_json({{"meals", true}, {"garbage", false}}, "a \"b\"", 2),
              R"({"features":[{"id":"meals","on":true},{"id":"garbage","on":false}],"wifi":"a \"b\"","others":2})");
    EXPECT_EQ(state_json({}, "\x83\x5c", 0), R"({"features":[],"wifi":"","others":0})");
}

TEST(Req014_Page, LoginNeedsAPasswordText) {
    EXPECT_EQ(parse_login(R"({"password":"k7m2x 9pf3w"})"), "k7m2x 9pf3w");
    for (const char* bad : {"", "x", "{}", "[]", R"({"password":1})", R"({"password":null})"}) EXPECT_FALSE(parse_login(bad)) << bad;
}

TEST(Req008_Page, FeaturesNeedAnIdAndAState) {
    EXPECT_EQ(parse_features(R"({"features":[{"id":"garbage","on":true},{"id":"meals","on":false}]})"), (Items{{"garbage", true}, {"meals", false}}));
    EXPECT_EQ(parse_features(R"({"features":[]})"), Items{});
    for (const char* bad : {"", "{}", R"({"features":{}})", R"({"features":["garbage"]})", R"({"features":[{"id":"garbage"}]})",
                            R"({"features":[{"id":1,"on":true}]})", R"({"features":[{"id":"garbage","on":"yes"}]})"})
        EXPECT_FALSE(parse_features(bad)) << bad;
}

TEST(Req008_Page, ErrorsHaveNames) {
    EXPECT_EQ(error_code(Error::None), "");
    EXPECT_EQ(error_code(Error::Mismatch), "mismatch");
    EXPECT_EQ(error_code(Error::AllOff), "all-off");
}
