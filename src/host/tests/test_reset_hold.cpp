// − と + の長押しで初期設定に戻す操作(REQ-013。phase12a Step 5)
#include <gtest/gtest.h>

#include "kyou/app.hpp"
#include "kyou/clock.hpp"
#include "sample_area.hpp"

using namespace std::chrono;
using kyou::App;
using kyou::ButtonAction;
using kyou::ButtonId;
using kyou::InputSource;

namespace {

constexpr auto kQuiet = sys_days{year{2026} / 12 / 16} + hours{15} - kyou::kJstOffset;    // 知らせのない時刻
constexpr auto kEvening = sys_days{year{2026} / 12 / 16} + hours{20} - kyou::kJstOffset;  // 前の晩の知らせ
constexpr int kSecond = 1000 / App::kTickMs;

const kyou::collection::ParseResult& area() {
    static const auto r = kyou::collection::parse_schedule(kyou::host::sample_area_text());
    return r;
}
struct FakeLed : kyou::Led {
    void set(bool) override {}
};
struct FakePage : kyou::Feature {
    void collect(std::optional<sys_seconds>, std::vector<kyou::Notice>&) const override {}
    kyou::EnterResult confirm(const kyou::Notice&, std::optional<sys_seconds>) override { return {}; }
    kyou::EnterResult enter(std::optional<sys_seconds>) override { return {}; }
};

struct Fixture {
    FakeLed led;
    FakePage second, third;
    kyou::reminder::Garbage garbage{area()};
    App app{{&garbage, &second, &third}, led};
    sys_seconds now = kQuiet;
    std::optional<kyou::Screen> screen;
    std::string log;
    int resets = 0;
    bool on = true;

    explicit Fixture(bool enabled = true) {
        if (enabled) app.enable_reset();
        update(true);
    }
    void update(bool advance) {
        const auto u = app.update(now, advance);
        if (u.redraw) screen = u.redraw;
        if (u.screen_on) on = *u.screen_on;
        resets += u.reset;
        log += u.log;
    }
    void run(int ticks) {
        for (int i = 0; i < ticks; i++) update(true);
    }
    void send(ButtonId id, ButtonAction action) {
        log += app.on_event({action, InputSource::Uart, id}, now);
        update(false);
    }
    void press(ButtonId id) { send(id, ButtonAction::Press); }
    void release(ButtonId id) { send(id, ButtonAction::Release); }
};

}  // namespace

TEST(Req013_Reset, FiveSecondsWithBothButtonsResetsOnce) {
    Fixture f;
    f.press(ButtonId::Minus);
    f.press(ButtonId::Plus);
    f.run(kSecond - 1);
    EXPECT_FALSE(f.screen->reset_seconds);
    f.run(1);
    EXPECT_EQ(f.screen->reset_seconds, 4);
    f.run(kSecond);
    EXPECT_EQ(f.screen->reset_seconds, 3);
    f.run(3 * kSecond - 1);
    EXPECT_EQ(f.screen->reset_seconds, 1);
    EXPECT_EQ(f.resets, 0);
    f.run(1);
    EXPECT_EQ(f.resets, 1);
    EXPECT_EQ(f.screen->reset_seconds, 0);
    f.run(10 * kSecond);
    f.release(ButtonId::Plus);  // 済んだあとに離しても、やめたことにならない
    EXPECT_EQ(f.resets, 1);
    EXPECT_EQ(f.log.find("cancelled"), std::string::npos);
}

TEST(Req013_Reset, LettingGoCancelsAndReturnsHome) {
    for (const auto released : {ButtonId::Minus, ButtonId::Plus}) {
        Fixture f;
        f.press(ButtonId::Plus);
        EXPECT_EQ(f.screen->page, 1u);  // 先に押したほうでは替わる
        f.press(ButtonId::Minus);
        EXPECT_EQ(f.screen->page, 1u);  // 2 つ目では替わらない
        f.run(5 * kSecond - 1);
        f.release(released);
        EXPECT_FALSE(f.screen->reset_seconds);
        EXPECT_EQ(f.screen->page, 0u);
        EXPECT_NE(f.log.find("kyou-board wifi: erase cancelled"), std::string::npos);
        f.run(10 * kSecond);  // もう片方は押したまま
        EXPECT_EQ(f.resets, 0);
        // 2 つとも離して押し直すと、はじめから数える
        f.release(ButtonId::Minus);
        f.release(ButtonId::Plus);
        f.press(ButtonId::Minus);
        f.press(ButtonId::Plus);
        f.run(5 * kSecond - 1);
        EXPECT_EQ(f.resets, 0);
        f.run(1);
        EXPECT_EQ(f.resets, 1);
    }
}

TEST(Req013_Reset, ShortOrSingleOrOtherPressesDoNothing) {
    for (const auto id : {ButtonId::Minus, ButtonId::Plus, ButtonId::Enter}) {
        Fixture f;
        f.press(id);
        f.run(20 * kSecond);
        EXPECT_EQ(f.resets, 0);
        EXPECT_FALSE(f.screen->reset_seconds);
    }
    Fixture f;  // Enter を足しても、− と + の代わりにならない
    f.press(ButtonId::Minus);
    f.press(ButtonId::Enter);
    f.run(20 * kSecond);
    EXPECT_EQ(f.resets, 0);
    Fixture quick;
    quick.press(ButtonId::Minus);
    quick.press(ButtonId::Plus);
    quick.release(ButtonId::Plus);
    quick.release(ButtonId::Minus);
    quick.run(20 * kSecond);
    EXPECT_EQ(quick.resets, 0);
    EXPECT_EQ(quick.log.find("wifi"), std::string::npos);
}

// 離したイベントを取りこぼしても、あとで片方を長く押しただけでは消えない
TEST(Req013_Reset, LostReleaseDoesNotTurnASinglePressIntoAReset) {
    Fixture f;
    f.press(ButtonId::Minus);  // 離したことが届かない
    f.run(3 * kSecond);
    const auto page = f.screen->page;
    f.press(ButtonId::Plus);
    EXPECT_NE(f.screen->page, page);  // ふつうに画面が替わる
    f.run(20 * kSecond);
    EXPECT_EQ(f.resets, 0);
    EXPECT_FALSE(f.screen->reset_seconds);
}

TEST(Req013_Reset, WorksWhileTheScreenIsOffAndKeepsItOn) {
    Fixture f;
    f.run(60 * kSecond);
    ASSERT_FALSE(f.on);
    f.press(ButtonId::Minus);
    f.press(ButtonId::Plus);
    EXPECT_TRUE(f.on);
    EXPECT_EQ(f.screen->page, 0u);
    f.run(5 * kSecond);
    EXPECT_EQ(f.resets, 1);
    EXPECT_TRUE(f.on);
}

TEST(Req013_Reset, EnterDoesNotConfirmBehindTheCountdown) {
    Fixture f;
    f.now = kEvening;
    f.run(3 * kSecond);
    ASSERT_TRUE(f.screen->band);
    f.press(ButtonId::Minus);
    f.press(ButtonId::Plus);
    f.run(2 * kSecond);
    f.press(ButtonId::Enter);
    EXPECT_EQ(f.log.find("done"), std::string::npos);
    f.release(ButtonId::Plus);
    EXPECT_TRUE(f.screen->band);  // 知らせは残っている
}

TEST(Req013_Reset, OffUnlessEnabled) {
    Fixture f(false);
    f.press(ButtonId::Minus);
    f.press(ButtonId::Plus);
    EXPECT_EQ(f.screen->page, 0u);  // 今までどおり、どちらでも画面が替わる(− で前へ、+ で戻る)
    f.run(20 * kSecond);
    EXPECT_EQ(f.resets, 0);
}
