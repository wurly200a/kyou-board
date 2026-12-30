// 初期設定の間の画面(REQ-012。phase12a Step 3)。値はすべて架空
#include <gtest/gtest.h>

#include "display_memory.hpp"
#include "kyou/setup_screens.hpp"
#include "kyou/ui/ui.hpp"

using namespace kyou::wifi;
using Kind = SetupView::Kind;
using State = Settings::State;

namespace {

constexpr int kSecond = SetupScreens::kTicksPerSecond;
constexpr const char* kPassword = "k7m2x9pf3w";

Settings in(State state) {
    Settings s;
    s.state = state;
    if (state != State::Unset) s.ssid = "example-home";
    if (state == State::Failed) s.failure = Failure::NotFound;
    return s;
}

struct Fixture {
    SetupScreens screens;
    SetupView view;
    bool on = true;
    std::string log;

    explicit Fixture(State state) : screens(in(state), "kyou-7f3a", kPassword) { run(1); }
    void run(int ticks) {
        for (int i = 0; i < ticks; i++) take(screens.update());
    }
    void take(const SetupScreens::Update& u) {
        if (u.redraw) view = *u.redraw;
        if (u.screen_on) on = *u.screen_on;
        log += u.log + "\n";
    }
    void push(kyou::ButtonId id) {
        screens.on_event({kyou::ButtonAction::Press, kyou::InputSource::Uart, id});
        take(screens.update(false));
    }
};

}  // namespace

TEST(Req012_Screens, GuidesFromJoiningToOpeningThePage) {
    Fixture f(State::Unset);
    EXPECT_EQ(f.view, (SetupView{Kind::Join, "kyou-7f3a", kPassword}));
    f.screens.set_joined(true);
    f.run(1);
    EXPECT_EQ(f.view.kind, Kind::Open);
    f.screens.set_joined(false);  // スマートフォンが離れたら、つなぎ方に戻る
    f.run(1);
    EXPECT_EQ(f.view.kind, Kind::Join);
    EXPECT_EQ(f.log.find(kPassword), std::string::npos);
}

// 見ていない間に QR コードへ戻ると、なぜ戻ったか分からない(実機で見つけた。2026-12-30)
TEST(Req012_Screens, FailureStaysUntilItIsSeen) {
    Fixture f(State::Failed);
    EXPECT_EQ(f.view, (SetupView{Kind::Failed, "", "", Failure::NotFound}));
    f.run(600 * kSecond);
    EXPECT_FALSE(f.on);
    EXPECT_EQ(f.view.kind, Kind::Failed);
    f.push(kyou::ButtonId::Plus);  // 1 回目は点けるだけ
    EXPECT_TRUE(f.on);
    EXPECT_EQ(f.view.kind, Kind::Failed);
    f.push(kyou::ButtonId::Enter);
    EXPECT_EQ(f.view.kind, Kind::Join);
    Fixture joined(State::Failed);  // スマートフォンがつながったら、すぐに次の案内へ
    joined.screens.set_joined(true);
    joined.run(1);
    EXPECT_EQ(joined.view.kind, Kind::Open);
    joined.screens.set_joined(false);
    joined.run(1);
    EXPECT_EQ(joined.view.kind, Kind::Join);
}

TEST(Req012_Screens, ConnectingShowsTheNameButDoesNotLogIt) {
    Fixture f(State::Trying);
    EXPECT_EQ(f.view, (SetupView{Kind::Connecting, "example-home", ""}));
    f.run(60 * kSecond);
    EXPECT_EQ(f.view.kind, Kind::Connecting);
    EXPECT_EQ(f.log.find("example-home"), std::string::npos);
}

TEST(Req012_Screens, TurnsOffAfterTenMinutesAndAnyButtonOnlyLightsIt) {
    for (const auto id : {kyou::ButtonId::Minus, kyou::ButtonId::Plus, kyou::ButtonId::Enter}) {
        Fixture f(State::Unset);
        f.run(600 * kSecond - 2);
        EXPECT_TRUE(f.on);
        f.run(1);
        EXPECT_FALSE(f.on);
        const auto before = f.view;
        f.push(id);
        EXPECT_TRUE(f.on);
        EXPECT_EQ(f.view, before);
        f.run(600 * kSecond - 1);  // 押してから数え直す
        EXPECT_TRUE(f.on);
        f.run(1);
        EXPECT_FALSE(f.on);
        f.screens.set_joined(true);  // つながったら、アドレスを見せるために点ける
        f.run(1);
        EXPECT_TRUE(f.on);
        EXPECT_EQ(f.view.kind, Kind::Open);
    }
}

// QR コードの形: 29 マス x 2 画素で、まわりに 3 画素の白い余白がある。3 つの隅に位置を示す四角がある
TEST(Req012_Screens, QrCodeHasAMarginAndFinderPatterns) {
    kyou::host::MemoryDisplay mem;
    kyou::ui::Ui ui(mem);
    ui.show_setup({Kind::Join, "kyou-7f3a", kPassword});
    ui.refresh();
    const auto& f = mem.last;
    for (int i = 0; i < 64; i++)
        for (int m = 0; m < 3; m++) {
            EXPECT_TRUE(f.lit(i, m) && f.lit(i, 63 - m) && f.lit(m, i) && f.lit(63 - m, i)) << i;
        }
    for (const auto& [x, y] : {std::pair{0, 0}, {22, 0}, {0, 22}})
        for (int i = 0; i < 7; i++) {
            EXPECT_FALSE(f.lit(3 + 2 * (x + i), 3 + 2 * y)) << x << "," << y;
            EXPECT_EQ(f.lit(3 + 2 * (x + i), 3 + 2 * (y + 1)), i != 0 && i != 6);
        }
}
