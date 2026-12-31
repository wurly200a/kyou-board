// アプリのループの中身(kyou::App。REQ-002、REQ-003。知らせが重なったときは test_notice.cpp)
#include <gtest/gtest.h>

#include <vector>

#include "kyou/app.hpp"
#include "kyou/clock.hpp"
#include "sample_area.hpp"

using namespace std::chrono;
using kyou::App;
using kyou::ButtonAction;
using kyou::ButtonEvent;
using kyou::ButtonId;
using kyou::InputSource;
using kyou::reminder::Garbage;

namespace {

sys_seconds jst(int y, unsigned m, unsigned d, int h, int min, int s = 0) {
    return sys_days{year{y} / m / d} + hours{h} + minutes{min} + seconds{s} - kyou::kJstOffset;
}

const kyou::collection::ParseResult& area() {
    static const auto r = kyou::collection::parse_schedule(kyou::host::sample_area_text());
    return r;
}

struct FakeLed : kyou::Led {
    std::vector<bool> calls;
    void set(bool on) override { calls.push_back(on); }
};

const ButtonEvent kEnter{ButtonAction::Press, InputSource::Uart, ButtonId::Enter};

// Enter を受けない間(1 秒)が過ぎるまで刻みを進める
void wait_hold(App& app, sys_seconds t) {
    for (int i = 0; i < App::kEnterHoldTicks; i++) app.update(t);
}

}  // namespace

// REQ-007: − / + は「済み」に触らない
TEST(Req007_App, MinusAndPlusDoNotTouchDone) {
    FakeLed led;
    Garbage garbage(area());
    App app({&garbage}, led);
    const auto t = jst(2026, 12, 16, 20, 0, 5);
    app.update(t);
    wait_hold(app, t);
    for (const auto id : {ButtonId::Minus, ButtonId::Plus})
        EXPECT_EQ(app.on_event({ButtonAction::Press, InputSource::Uart, id}, t), "");
    EXPECT_EQ(garbage.done(), kyou::reminder::DoneState{});
}

// 画面は最初と、中身が変わったときだけ描く
TEST(Req001_App, RedrawsOnlyWhenChanged) {
    FakeLed led;
    Garbage garbage(area());
    App app({&garbage}, led);
    EXPECT_TRUE(app.update(jst(2026, 12, 16, 15, 0, 0)).redraw);
    EXPECT_FALSE(app.update(jst(2026, 12, 16, 15, 0, 30)).redraw);
    EXPECT_TRUE(app.update(jst(2026, 12, 16, 15, 1, 0)).redraw);
    EXPECT_TRUE(led.calls.empty());  // 知らせのない時刻は LED に触らない
}

// REQ-002: 知らせの間は 0.5 秒(2 刻み)ごとに点灯・消灯。ログはモードが変わったときだけ
TEST(Req002_App, BlinksWhileNotifying) {
    FakeLed led;
    Garbage garbage(area());
    App app({&garbage}, led);
    const auto t = jst(2026, 12, 16, 19, 59, 59);
    EXPECT_EQ(app.update(t).log, "");
    const auto u = app.update(jst(2026, 12, 16, 20, 0, 0));
    EXPECT_EQ(u.log, "kyou-board led: blink");
    ASSERT_TRUE(u.redraw);
    ASSERT_TRUE(u.redraw->band);
    EXPECT_EQ(u.redraw->band->text, "明日 資源・枝木");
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

// REQ-002・003: Enter で知らせが止まり(LED を消す)、もう一度の Enter で戻る。解放は何もしない
TEST(Req003_App, DoneStopsAndUndoResumes) {
    FakeLed led;
    Garbage garbage(area());
    App app({&garbage}, led);
    const auto t = jst(2026, 12, 16, 20, 0, 5);
    app.update(t);
    wait_hold(app, t);
    EXPECT_EQ(app.on_event({ButtonAction::Release, InputSource::Uart, ButtonId::Enter}, t), "");
    EXPECT_EQ(app.on_event(kEnter, t), "kyou-board reminder: done 2026-12-17");
    auto u = app.update(t, false);
    EXPECT_EQ(u.log, "kyou-board led: off");
    ASSERT_TRUE(u.redraw);
    EXPECT_TRUE(u.redraw->garbage.tomorrow.done);
    EXPECT_FALSE(u.redraw->band);
    EXPECT_EQ(led.calls.back(), false);

    wait_hold(app, t);
    EXPECT_EQ(app.on_event(kEnter, t), "kyou-board reminder: undo 2026-12-17");
    u = app.update(t, false);
    EXPECT_EQ(u.log, "kyou-board led: blink");
    ASSERT_TRUE(u.redraw);
    ASSERT_TRUE(u.redraw->band);
    EXPECT_EQ(u.redraw->band->text, "明日 資源・枝木");
    EXPECT_EQ(led.calls.back(), true);
}

// REQ-003: 二度押しで、すぐに取り消さない(1 秒。描き直しだけでは進まない)
TEST(Req003_App, DoublePressDoesNotUndo) {
    FakeLed led;
    Garbage garbage(area());
    App app({&garbage}, led);
    const auto t = jst(2026, 12, 17, 3, 0);  // 知らせ(帯)のない時刻でも同じ
    app.update(t);
    EXPECT_EQ(app.on_event(kEnter, t), "kyou-board reminder: done 2026-12-17");
    for (int i = 0; i < 10; i++) app.update(t, false);
    EXPECT_EQ(app.on_event(kEnter, t), "kyou-board enter: ignored (too soon)");
    for (int i = 0; i < App::kEnterHoldTicks - 1; i++) app.update(t);
    EXPECT_EQ(app.on_event(kEnter, t), "kyou-board enter: ignored (too soon)");
    EXPECT_TRUE(garbage.done().date);
    app.update(t);
    EXPECT_EQ(app.on_event(kEnter, t), "kyou-board reminder: undo 2026-12-17");
    // 刻み kEnterHoldTicks - 1 回分の間は必ず空く(1 回目の刻みはすぐ来ることがある)
    static_assert((App::kEnterHoldTicks - 1) * App::kTickMs >= 1000);
}

// REQ-003: 出たばかりの知らせは、読む前の Enter で確認しない。時刻だけが変わったときは受ける
TEST(Req003_App, FreshNotificationIsNotConfirmed) {
    FakeLed led;
    Garbage garbage(area());
    App app({&garbage}, led);
    app.update(jst(2026, 12, 16, 19, 59, 59));
    const auto t = jst(2026, 12, 16, 20, 0, 0);
    app.update(t);
    EXPECT_EQ(app.on_event(kEnter, t), "kyou-board enter: ignored (too soon)");
    wait_hold(app, t);
    const auto next_minute = jst(2026, 12, 16, 20, 1, 0);
    EXPECT_TRUE(app.update(next_minute).redraw);
    EXPECT_EQ(app.on_event(kEnter, next_minute), "kyou-board reminder: done 2026-12-17");
}

TEST(Req003_App, IgnoredOutsideTheHours) {
    FakeLed led;
    Garbage garbage(area());
    App app({&garbage}, led);
    const auto t = jst(2026, 12, 16, 15, 0);
    app.update(t);
    EXPECT_EQ(app.on_event(kEnter, t), "kyou-board reminder: enter ignored (outside the hours)");
    EXPECT_FALSE(app.update(t, false).redraw);
    EXPECT_EQ(garbage.done(), kyou::reminder::DoneState{});
}
