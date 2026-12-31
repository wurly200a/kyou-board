// 画面の並び(REQ-007。phase11a Step 3)。今の製品の画面は 1 つなので、試験用の機能を足して確かめる
#include <gtest/gtest.h>

#include "kyou/app.hpp"
#include "kyou/clock.hpp"
#include "kyou/page.hpp"
#include "sample_area.hpp"

using namespace std::chrono;
using kyou::App;
using kyou::ButtonAction;
using kyou::ButtonEvent;
using kyou::ButtonId;
using kyou::InputSource;
using kyou::PageRing;

namespace {

constexpr auto kQuiet = sys_days{year{2026} / 12 / 16} + hours{15} - kyou::kJstOffset;    // 知らせのない時刻
constexpr auto kEvening = sys_days{year{2026} / 12 / 16} + hours{20} - kyou::kJstOffset;  // 前の晩の知らせ
constexpr int kReturnTicks = 30 * 1000 / App::kTickMs;

ButtonEvent press(ButtonId id) { return {ButtonAction::Press, InputSource::Uart, id}; }

struct NullLed : kyou::Led {
    void set(bool) override {}
};

struct FakePage : kyou::Feature {
    void collect(std::optional<sys_seconds>, std::vector<kyou::Notice>&) const override {}
    kyou::EnterResult confirm(const kyou::Notice&, std::optional<sys_seconds>) override { return {}; }
    kyou::EnterResult enter(std::optional<sys_seconds>) override { return {false, "fake: enter"}; }
};

struct Fixture {
    NullLed led;
    FakePage second, third;
    kyou::collection::ParseResult rules = kyou::collection::parse_schedule(kyou::host::sample_area_text());
    kyou::reminder::Garbage garbage{rules};
    App app{{&garbage, &second, &third}, led};
};

}  // namespace

TEST(Req007_PageRing, WrapsAtBothEnds) {
    PageRing ring(3, 10);
    EXPECT_TRUE(ring.previous());
    EXPECT_EQ(ring.current(), 2u);
    EXPECT_TRUE(ring.next());
    EXPECT_EQ(ring.current(), 0u);
    EXPECT_TRUE(ring.next());
    EXPECT_EQ(ring.current(), 1u);
}

TEST(Req007_PageRing, SinglePageNeverMoves) {
    PageRing ring(1, 2);
    EXPECT_FALSE(ring.next());
    EXPECT_FALSE(ring.previous());
    for (int i = 0; i < 5; i++) EXPECT_FALSE(ring.tick());
    EXPECT_EQ(ring.current(), 0u);
}

// − / + で切り替わり、Enter は今の画面の機能に渡る
TEST(Req007_App, MinusAndPlusTurnPages) {
    Fixture f;
    EXPECT_EQ(f.app.update(kQuiet).redraw->page, 0u);
    EXPECT_EQ(f.app.on_event(press(ButtonId::Plus), kQuiet), "kyou-board page: 2/3");
    const auto u = f.app.update(kQuiet, false);
    ASSERT_TRUE(u.redraw);
    EXPECT_EQ(u.redraw->page, 1u);
    EXPECT_EQ(f.app.on_event(press(ButtonId::Enter), kQuiet), "fake: enter");
    EXPECT_EQ(f.app.on_event(press(ButtonId::Minus), kQuiet), "kyou-board page: 1/3");
    EXPECT_EQ(f.app.on_event(press(ButtonId::Minus), kQuiet), "kyou-board page: 3/3");
    EXPECT_EQ(f.app.on_event({ButtonAction::Release, InputSource::Uart, ButtonId::Plus}, kQuiet), "");
}

// 最後の操作から 30 秒で戻る。Enter も操作に数える
TEST(Req007_App, ReturnsAfterThirtySeconds) {
    Fixture f;
    f.app.on_event(press(ButtonId::Plus), kQuiet);
    for (int i = 0; i < kReturnTicks - 1; i++) EXPECT_EQ(f.app.update(kQuiet).log, "") << i;
    f.app.on_event(press(ButtonId::Enter), kQuiet);
    for (int i = 0; i < kReturnTicks - 1; i++) EXPECT_EQ(f.app.update(kQuiet).log, "") << i;
    const auto u = f.app.update(kQuiet);
    EXPECT_EQ(u.log, "kyou-board page: 1/3");
    ASSERT_TRUE(u.redraw);
    EXPECT_EQ(u.redraw->page, 0u);
}

// 知らせの帯は、どの画面でも出たままで、Enter はその知らせを確認する
TEST(Req007_App, NoticeStaysOnEveryPage) {
    Fixture f;
    for (int i = 0; i <= App::kEnterHoldTicks; i++) f.app.update(kEvening);
    f.app.on_event(press(ButtonId::Plus), kEvening);
    const auto u = f.app.update(kEvening, false);
    ASSERT_TRUE(u.redraw && u.redraw->band);
    EXPECT_EQ(u.redraw->band->text, "明日 資源・枝木");
    EXPECT_EQ(f.app.on_event(press(ButtonId::Enter), kEvening), "kyou-board reminder: done 2026-12-17");
}

// 今の製品と同じ、画面が 1 つのとき: − / + で何も起きない
TEST(Req007_App, NothingHappensWithOnePage) {
    Fixture f;
    App app({&f.garbage}, f.led);
    app.update(kQuiet);
    EXPECT_EQ(app.on_event(press(ButtonId::Plus), kQuiet), "");
    EXPECT_EQ(app.on_event(press(ButtonId::Minus), kQuiet), "");
    EXPECT_FALSE(app.update(kQuiet, false).redraw);
}
