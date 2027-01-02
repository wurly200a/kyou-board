// 情報の画面(REQ-014。phase12b Step 2)。名前とアドレスは架空
#include <gtest/gtest.h>

#include "kyou/app.hpp"
#include "kyou/clock.hpp"
#include "sample_area.hpp"

using namespace std::chrono;
using kyou::App;
using kyou::ButtonAction;
using kyou::ButtonId;

namespace {

constexpr auto kQuiet = sys_days{year{2026} / 12 / 16} + hours{15} - kyou::kJstOffset;    // 知らせのない時刻
constexpr auto kEvening = sys_days{year{2026} / 12 / 16} + hours{20} - kyou::kJstOffset;  // 前の晩の知らせ

struct LastLed : kyou::Led {
    void set(bool) override { calls++; }
    int calls = 0;
};

struct Fixture {
    LastLed led;
    kyou::collection::ParseResult rules = kyou::collection::parse_schedule(kyou::host::sample_area_text());
    kyou::reminder::Garbage garbage{rules};
    kyou::info::Board info{"kyou-7f3a"};
    App app{{&garbage}, led, &info};

    std::string push(ButtonId id, sys_seconds t) { return app.on_event({ButtonAction::Press, kyou::InputSource::Uart, id}, t); }
    void ticks(int n, sys_seconds t) {
        for (int i = 0; i < n; i++) app.update(t);
    }
};

}  // namespace

TEST(Req014_Info, IsTheLastPageAndFollowsTheAddress) {
    Fixture f;
    EXPECT_FALSE(f.app.update(kQuiet).redraw->info);
    EXPECT_EQ(f.push(ButtonId::Minus, kQuiet), "kyou-board page: 2/2");
    auto s = f.app.update(kQuiet, false).redraw;
    ASSERT_TRUE(s && s->info);
    EXPECT_EQ(*s->info, (kyou::info::View{"kyou-7f3a", ""}));
    f.info.set_address("192.168.1.23");
    s = f.app.update(kQuiet).redraw;
    ASSERT_TRUE(s && s->info);
    EXPECT_EQ(s->info->address, "192.168.1.23");
    EXPECT_FALSE(s->info->qr);  // パスワードがなければ、設定画面は開けない
}

// Enter で QR コードと文字を切り替える。画面を離れると QR コードに戻る
TEST(Req025_Info, EnterSwitchesBetweenTheCodeAndTheText) {
    Fixture f;
    f.info.set_password("k7m2x9pf3w");
    f.app.update(kQuiet);
    f.push(ButtonId::Minus, kQuiet);
    EXPECT_FALSE(f.app.update(kQuiet, false).redraw->info->qr);  // つながっていない間は、文字だけ
    EXPECT_EQ(f.push(ButtonId::Enter, kQuiet), "");
    f.info.set_address("192.168.1.23");
    EXPECT_TRUE(f.app.update(kQuiet).redraw->info->qr);
    EXPECT_EQ(f.push(ButtonId::Enter, kQuiet), "kyou-board info: text");
    EXPECT_FALSE(f.app.update(kQuiet, false).redraw->info->qr);
    EXPECT_EQ(f.push(ButtonId::Enter, kQuiet), "kyou-board info: qr");
    EXPECT_TRUE(f.app.update(kQuiet, false).redraw->info->qr);
    f.push(ButtonId::Enter, kQuiet);
    f.app.update(kQuiet, false);
    f.push(ButtonId::Plus, kQuiet);
    f.app.update(kQuiet, false);
    f.push(ButtonId::Plus, kQuiet);
    EXPECT_TRUE(f.app.update(kQuiet, false).redraw->info->qr);
}

TEST(Req025_Info, TheCodeOpensTheSettingsPageWithThePassword) {
    EXPECT_EQ(kyou::info::login_url({"kyou-7f3a", "192.168.1.23", "k7m2x9pf3w"}), "http://kyou-7f3a.local/#k7m2x9pf3w");
}

// 帯を重ねず、見えない知らせを Enter で確認しない。LED は点滅を続ける
TEST(Req014_Info, HidesTheBandAndDoesNotConfirm) {
    Fixture f;
    EXPECT_TRUE(f.app.update(kEvening).redraw->band);
    f.ticks(App::kEnterHoldTicks, kEvening);
    f.push(ButtonId::Plus, kEvening);
    EXPECT_FALSE(f.app.update(kEvening, false).redraw->band);
    const int calls = f.led.calls;
    f.ticks(App::kEnterHoldTicks, kEvening);
    EXPECT_GT(f.led.calls, calls);
    EXPECT_EQ(f.push(ButtonId::Enter, kEvening), "");
    EXPECT_FALSE(f.garbage.done().date);

    // 戻った直後は、帯を見る前に確認しない
    f.push(ButtonId::Plus, kEvening);
    EXPECT_TRUE(f.app.update(kEvening, false).redraw->band);
    EXPECT_EQ(f.push(ButtonId::Enter, kEvening), "kyou-board enter: ignored (too soon)");
    f.ticks(App::kEnterHoldTicks, kEvening);
    f.push(ButtonId::Enter, kEvening);
    EXPECT_TRUE(f.garbage.done().date);
}

// パスワードを読みながら入れられるように、30 秒では戻らず、1 分で消えるときに戻る。Enter を押すと数え直す
TEST(Req014_Info, StaysUntilTheScreenTurnsOff) {
    Fixture f;
    f.app.update(kQuiet);
    f.push(ButtonId::Plus, kQuiet);
    f.ticks(App::kScreenOffTicks - 1, kQuiet);
    f.push(ButtonId::Enter, kQuiet);
    std::string log;
    for (int i = 0; i < App::kScreenOffTicks - 1; i++) log += f.app.update(kQuiet).log;
    EXPECT_EQ(log, "");
    EXPECT_EQ(f.app.update(kQuiet).log, "kyou-board page: 1/2\nkyou-board screen: off");
    f.push(ButtonId::Enter, kQuiet);
    EXPECT_FALSE(f.app.update(kQuiet, false).redraw);  // 点けると、もうふだんの画面
}

// REQ-008: 使える機能がすべて無効のときは、情報の画面だけになる。知らせも出さない
TEST(Req008_App, WithoutFeaturesOnlyTheInformationPageIsLeft) {
    Fixture f;
    App app({}, f.led, &f.info);
    const auto u = app.update(kEvening);
    ASSERT_TRUE(u.redraw);
    EXPECT_TRUE(u.redraw->info);
    EXPECT_FALSE(u.redraw->band);
    EXPECT_EQ(u.log, "");
    EXPECT_EQ(app.on_event({ButtonAction::Press, kyou::InputSource::Uart, ButtonId::Plus}, kEvening), "");
    EXPECT_EQ(f.led.calls, 0);
}
