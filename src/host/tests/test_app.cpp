// アプリのループの中身(kyou::reminder::App。REQ-002、REQ-003。phase08b Step 0 の決めること 3・4)
#include <gtest/gtest.h>

#include <vector>

#include "kyou/app.hpp"
#include "kyou/clock.hpp"
#include "kyou/rules_data.hpp"

using namespace std::chrono;
using kyou::ButtonAction;
using kyou::ButtonEvent;
using kyou::ButtonId;
using kyou::InputSource;
using kyou::reminder::App;
using kyou::reminder::Notify;

namespace {

sys_seconds jst(int y, unsigned m, unsigned d, int h, int min, int s = 0) {
    return sys_days{year{y} / m / d} + hours{h} + minutes{min} + seconds{s} - kyou::kJstOffset;
}

const kyou::collection::ParseResult& area() {
    static const auto r = kyou::collection::parse_schedule(kyou::default_rules_text());
    return r;
}

struct FakeLed : kyou::Led {
    std::vector<bool> calls;
    void set(bool on) override { calls.push_back(on); }
};

const ButtonEvent kDone{ButtonAction::Press, InputSource::Uart, ButtonId::First};
const ButtonEvent kUndo{ButtonAction::Press, InputSource::Uart, ButtonId::Second};

}  // namespace

TEST(Req003_App, ButtonMeaning) {
    EXPECT_EQ(kyou::reminder::button_meaning(ButtonId::First), kyou::reminder::Button::Done);
    EXPECT_EQ(kyou::reminder::button_meaning(ButtonId::Second), kyou::reminder::Button::Undo);
}

// 画面は最初と、中身が変わったときだけ描く
TEST(Req001_App, RedrawsOnlyWhenChanged) {
    FakeLed led;
    App app(area(), led);
    EXPECT_TRUE(app.update(jst(2026, 12, 16, 15, 0, 0)).redraw);
    EXPECT_FALSE(app.update(jst(2026, 12, 16, 15, 0, 30)).redraw);
    EXPECT_TRUE(app.update(jst(2026, 12, 16, 15, 1, 0)).redraw);
    EXPECT_TRUE(led.calls.empty());  // 知らせのない時刻は LED に触らない
}

// REQ-002: 知らせの間は 0.5 秒(2 刻み)ごとに点灯・消灯。ログはモードが変わったときだけ
TEST(Req002_App, BlinksWhileNotifying) {
    FakeLed led;
    App app(area(), led);
    const auto t = jst(2026, 12, 16, 19, 59, 59);
    EXPECT_EQ(app.update(t).log, "");
    const auto u = app.update(jst(2026, 12, 16, 20, 0, 0));
    EXPECT_EQ(u.log, "kyou-board led: blink");
    ASSERT_TRUE(u.redraw);
    EXPECT_EQ(u.redraw->notify, Notify::Evening);
    for (int i = 0; i < 6; i++) EXPECT_EQ(app.update(jst(2026, 12, 16, 20, 0, 1)).log, "");
    EXPECT_EQ(led.calls, (std::vector<bool>{true, false, true, false}));  // 点灯から始め、2 刻みごとに入れ替え
    // advance = false では進めない
    app.update(jst(2026, 12, 16, 20, 0, 2), false);
    app.update(jst(2026, 12, 16, 20, 0, 2), false);
    EXPECT_EQ(led.calls.size(), 4u);
    // 知らせの時間帯が終わると消える
    const auto off = app.update(jst(2026, 12, 17, 0, 0, 0));
    EXPECT_EQ(off.log, "kyou-board led: off");
    EXPECT_EQ(led.calls.back(), false);
}

// REQ-002・003: 「済み」で知らせが止まり(LED を消す)、取り消すと戻る。解放は何もしない
TEST(Req003_App, DoneStopsAndUndoResumes) {
    FakeLed led;
    App app(area(), led);
    const auto t = jst(2026, 12, 16, 20, 0, 5);
    app.update(t);
    EXPECT_EQ(app.on_event({ButtonAction::Release, InputSource::Uart, ButtonId::First}, t), "");
    EXPECT_EQ(app.on_event(kDone, t), "kyou-board reminder: done 2026-12-17");
    auto u = app.update(t, false);
    EXPECT_EQ(u.log, "kyou-board led: off");
    ASSERT_TRUE(u.redraw);
    EXPECT_TRUE(u.redraw->tomorrow.done);
    EXPECT_EQ(u.redraw->notify, Notify::None);
    EXPECT_EQ(led.calls.back(), false);

    EXPECT_EQ(app.on_event(kDone, t), "kyou-board reminder: already done 2026-12-17");
    EXPECT_FALSE(app.update(t, false).redraw);

    EXPECT_EQ(app.on_event(kUndo, t), "kyou-board reminder: undo 2026-12-17");
    u = app.update(t, false);
    EXPECT_EQ(u.log, "kyou-board led: blink");
    ASSERT_TRUE(u.redraw);
    EXPECT_EQ(u.redraw->notify, Notify::Evening);
    EXPECT_EQ(led.calls.back(), true);
}

TEST(Req003_App, IgnoredOutsideTheHours) {
    FakeLed led;
    App app(area(), led);
    const auto t = jst(2026, 12, 16, 15, 0);
    app.update(t);
    EXPECT_EQ(app.on_event(kDone, t), "kyou-board reminder: done ignored (outside the hours)");
    EXPECT_FALSE(app.update(t, false).redraw);
    EXPECT_EQ(app.done(), kyou::reminder::DoneState{});
}
