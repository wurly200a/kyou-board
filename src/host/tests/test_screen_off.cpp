// 画面の自動消灯(REQ-020。phase11c Step 1)。起動か最後のボタンから 1 分で消え、最初の押下は点けるだけ。知らせは LED だけ
#include <gtest/gtest.h>

#include <string>

#include "display_memory.hpp"
#include "kyou/app.hpp"
#include "kyou/clock.hpp"
#include "kyou/rules_data.hpp"

using namespace std::chrono;
using kyou::App;
using kyou::ButtonAction;
using kyou::ButtonEvent;
using kyou::ButtonId;
using kyou::InputSource;

namespace {

constexpr auto kQuiet = sys_days{year{2026} / 12 / 16} + hours{15} - kyou::kJstOffset;    // 知らせのない時刻
constexpr auto kEvening = sys_days{year{2026} / 12 / 16} + hours{20} - kyou::kJstOffset;  // 前の晩の知らせ
constexpr int kMinute = 60 * 1000 / App::kTickMs;

ButtonEvent press(ButtonId id) { return {ButtonAction::Press, InputSource::Uart, id}; }

const kyou::collection::ParseResult& area() {
    static const auto r = kyou::collection::parse_schedule(kyou::default_rules_text());
    return r;
}

struct FakeLed : kyou::Led {
    int changes = 0;
    void set(bool) override { changes++; }
};

struct FakePage : kyou::Feature {
    void collect(std::optional<sys_seconds>, std::vector<kyou::Notice>&) const override {}
    kyou::EnterResult confirm(const kyou::Notice&, std::optional<sys_seconds>) override { return {}; }
    kyou::EnterResult enter(std::optional<sys_seconds>) override { return {false, "fake: enter"}; }
};

struct Fixture {
    FakeLed led;
    FakePage second;
    kyou::reminder::Garbage garbage{area()};
    App app{{&garbage, &second}, led};
    kyou::host::MemoryDisplay display;
    std::string log;

    void update(std::optional<sys_seconds> t, bool advance = true) {
        const auto u = app.update(t, advance);
        if (u.screen_on) display.set_on(*u.screen_on);
        if (!u.log.empty()) log += u.log + "\n";
    }
    void run(int ticks, std::optional<sys_seconds> t) {
        for (int i = 0; i < ticks; i++) update(t);
    }
    std::string push(ButtonId id, sys_seconds t) {
        const auto line = app.on_event(press(id), t);
        update(t, false);
        return line;
    }
};

}  // namespace

TEST(Req020_ScreenOff, TurnsOffOneMinuteAfterBoot) {
    Fixture f;
    f.run(kMinute - 1, kQuiet);
    EXPECT_TRUE(f.display.on);
    f.update(kQuiet);
    EXPECT_FALSE(f.display.on);
    EXPECT_EQ(f.log, "kyou-board screen: off\n");
    f.run(kMinute * 3, kQuiet);  // 消えたまま。ログもくり返さない
    EXPECT_FALSE(f.display.on);
    EXPECT_EQ(f.log, "kyou-board screen: off\n");
}

// 時刻が合う前も同じ
TEST(Req020_ScreenOff, AlsoBeforeTheTimeIsKnown) {
    Fixture f;
    f.run(kMinute, std::nullopt);
    EXPECT_FALSE(f.display.on);
}

// どのボタンでも数え直す。解放では数え直さない
TEST(Req020_ScreenOff, EveryPressRestartsTheMinute) {
    for (const auto id : {ButtonId::Minus, ButtonId::Plus, ButtonId::Enter}) {
        Fixture f;
        f.run(kMinute - 1, kQuiet);
        f.push(id, kQuiet);
        f.run(kMinute - 1, kQuiet);
        EXPECT_TRUE(f.display.on);
        f.app.on_event({ButtonAction::Release, InputSource::Uart, id}, kQuiet);
        f.update(kQuiet);
        EXPECT_FALSE(f.display.on);
    }
}

// 消えているときの最初の押下は点けるだけ。画面は替わらず、ふだんの画面が出る
TEST(Req020_ScreenOff, FirstPressOnlyTurnsItOn) {
    for (const auto id : {ButtonId::Minus, ButtonId::Plus, ButtonId::Enter}) {
        Fixture f;
        f.push(ButtonId::Plus, kQuiet);  // 2 番目の画面にしておく。消える前に、ふだんの画面に戻る
        f.run(kMinute, kQuiet);
        ASSERT_FALSE(f.display.on);
        f.log.clear();
        EXPECT_EQ(f.push(id, kQuiet), "kyou-board screen: on");
        EXPECT_TRUE(f.display.on);
        EXPECT_EQ(f.log, "");
        EXPECT_EQ(f.push(ButtonId::Plus, kQuiet), "kyou-board page: 2/2");  // 2 回目からは、いつもの動き
    }
}

// 消えている間に始まった知らせは、画面を点けずに LED だけで知らせる
TEST(Req020_ScreenOff, NoticesUseOnlyTheLed) {
    Fixture f;
    f.run(kMinute, kQuiet);
    ASSERT_FALSE(f.display.on);
    f.log.clear();
    f.run(kMinute, kEvening);
    EXPECT_FALSE(f.display.on);
    EXPECT_EQ(f.log, "kyou-board led: blink\n");
    EXPECT_GT(f.led.changes, 10);
}

// 消えているときの Enter で「済み」にならない。続けてすぐ押しても、読む前なので受けない
TEST(Req020_ScreenOff, EnterDoesNotConfirmUnseenNotices) {
    Fixture f;
    f.run(kMinute, kEvening);
    ASSERT_FALSE(f.display.on);
    EXPECT_EQ(f.push(ButtonId::Enter, kEvening), "kyou-board screen: on");
    EXPECT_EQ(f.push(ButtonId::Enter, kEvening), "kyou-board enter: ignored (too soon)");
    EXPECT_FALSE(f.garbage.done().date);
    f.run(App::kEnterHoldTicks, kEvening);
    EXPECT_EQ(f.push(ButtonId::Enter, kEvening), "kyou-board reminder: done 2026-12-17");
}

// 消えている間も中身は新しくしておく(点けた瞬間に、今の画面が出る)
TEST(Req020_ScreenOff, KeepsDrawingWhileOff) {
    Fixture f;
    f.run(kMinute, kQuiet);
    ASSERT_FALSE(f.display.on);
    EXPECT_TRUE(f.app.update(kQuiet + minutes{1}).redraw);
}

TEST(Req020_ScreenOff, ExpireTurnsItOffAtTheNextTick) {
    Fixture f;
    f.update(kQuiet);
    f.app.expire_screen();
    f.update(kQuiet, false);
    EXPECT_TRUE(f.display.on);
    f.update(kQuiet);
    EXPECT_FALSE(f.display.on);
}
