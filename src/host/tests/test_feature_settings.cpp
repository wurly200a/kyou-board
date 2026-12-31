// 機能の有効・無効と画面の並びの設定(REQ-008。phase12b Step 1)
#include <gtest/gtest.h>

#include "kyou/feature_settings.hpp"

using namespace kyou::features;

namespace {

const Items kKnown{{"meals", true}, {"garbage", true}};

struct OneValue : kyou::Storage {
    std::optional<std::string> value;
    std::optional<std::string> read(std::string_view key) override { return key == kKey ? value : std::nullopt; }
    bool write(std::string_view, std::string_view) override { return false; }
};

}  // namespace

TEST(Req008_Settings, RoundTripKeepsOrderAndState) {
    const Items items{{"garbage", true}, {"meals", false}};
    EXPECT_EQ(encode(items), "v1 garbage=on meals=off");
    EXPECT_EQ(decode(encode(items)), items);
    EXPECT_EQ(decode("v1"), Items{});
}

TEST(Req008_Settings, UnknownVersionsAreRejectedAndBrokenItemsIgnored) {
    for (const char* bad : {"", "v2 garbage=on", "v10 garbage=on", "garbage=on"}) EXPECT_FALSE(decode(bad)) << bad;
    EXPECT_EQ(decode("v1 =on  Garbage=on meals=maybe later rain=off garbage=on garbage=off averyveryverylongname=on"),
              (Items{{"rain", false}, {"garbage", true}}));
}

TEST(Req008_Settings, NothingSavedMeansTheDefaults) { EXPECT_EQ(arrange(std::nullopt, kKnown), kKnown); }

TEST(Req008_Settings, SavedOrderIsUsedAndNewFeaturesComeLast) {
    const Items known{{"meals", true}, {"garbage", true}, {"rain", false}};
    EXPECT_EQ(arrange(Items{{"garbage", true}, {"meals", false}}, known), (Items{{"garbage", true}, {"meals", false}, {"rain", false}}));
}

// go-han を入れずにビルドした版に替えて、また戻しても、前の設定が残る
TEST(Req008_Settings, FeaturesMissingFromThisBuildAreHiddenButKept) {
    const Items saved{{"meals", true}, {"garbage", true}}, known{{"garbage", true}};
    EXPECT_EQ(arrange(saved, known), (Items{{"garbage", true}}));
    EXPECT_EQ(merge({{"garbage", false}}, saved), (Items{{"garbage", false}, {"meals", true}}));
    EXPECT_EQ(merge({{"garbage", true}}, std::nullopt), (Items{{"garbage", true}}));
}

TEST(Req008_Settings, ChoiceMustNameEachFeatureOnceAndKeepOneOn) {
    EXPECT_EQ(check({{"garbage", true}, {"meals", false}}, kKnown), Error::None);
    EXPECT_EQ(check({{"garbage", false}, {"meals", false}}, kKnown), Error::AllOff);
    for (const Items& bad : {Items{}, Items{{"garbage", true}}, Items{{"garbage", true}, {"garbage", true}}, Items{{"garbage", true}, {"rain", true}},
                             Items{{"garbage", true}, {"meals", true}, {"rain", true}}})
        EXPECT_EQ(check(bad, kKnown), Error::Mismatch) << encode(bad);
}

TEST(Req008_Settings, LoadWorksWithoutStorage) {
    EXPECT_FALSE(load(nullptr));
    OneValue s;
    EXPECT_FALSE(load(&s));
    s.value = "v1 garbage=off";
    EXPECT_EQ(load(&s), (Items{{"garbage", false}}));
    s.value = "broken";
    EXPECT_FALSE(load(&s));
}
