#include <gtest/gtest.h>

#include <SDL.h>

#include <cstdlib>
#include <string>
#include <vector>

#include "display_sdl.hpp"
#include "kyou/input.hpp"
#include "kyou/ui/ui.hpp"

using kyou::host::SdlDisplay;

// REQ-101: SDL ウィンドウに画面を出せる(画面のない環境でも試せるよう、SDL の dummy ドライバで動かす)
TEST(Req101_SdlWindow, ShowsTheFrameScaled) {
    setenv("SDL_VIDEODRIVER", "dummy", 1);
    SdlDisplay sdl(4);
    ASSERT_EQ(sdl.error(), "");
    kyou::ui::Ui ui(sdl);
    ui.show_placeholder("0.1.0");
    ui.refresh();
    // 枠(拡大前の (0,0))は点灯、4 倍なので (3,3) まで同じ。内側の空白は消灯
    EXPECT_EQ(sdl.pixel(0, 0), SdlDisplay::kLit);
    EXPECT_EQ(sdl.pixel(3, 3), SdlDisplay::kLit);
    EXPECT_EQ(sdl.pixel(4, 4), SdlDisplay::kDark);
    EXPECT_EQ(sdl.pixel(127 * 4 + 3, 63 * 4 + 3), SdlDisplay::kLit);
    EXPECT_EQ(sdl.pixel(118 * 4, 54 * 4), SdlDisplay::kDark);
}

static void push_key(Uint32 type, bool repeat = false, SDL_Keycode key = SDLK_SPACE) {
    SDL_Event e{};
    e.type = type;
    e.key.keysym.sym = key;
    e.key.repeat = repeat ? 1 : 0;
    ASSERT_EQ(SDL_PushEvent(&e), 1) << SDL_GetError();
}

// REQ-003: ホストではキー入力で同じ操作ができる(Space = 1 つ目、Backspace = 2 つ目のボタン。押下・解放がイベントになる)
TEST(Req003_HostKey, SpaceAndBackspaceBecomeButtonEvents) {
    setenv("SDL_VIDEODRIVER", "dummy", 1);
    SdlDisplay sdl;
    ASSERT_EQ(sdl.error(), "");
    std::vector<std::string> got;
    sdl.on_button = [&got](const kyou::ButtonEvent& e) { got.push_back(kyou::input_message(e)); };
    push_key(SDL_KEYDOWN);
    push_key(SDL_KEYDOWN, true);  // キーの自動の繰り返しは無視する
    push_key(SDL_KEYUP);
    push_key(SDL_KEYDOWN, false, SDLK_BACKSPACE);
    push_key(SDL_KEYDOWN, false, SDLK_a);  // ほかのキーは無視する
    EXPECT_TRUE(sdl.pump());
    EXPECT_EQ(got, (std::vector<std::string>{"kyou-board input: button press (key)",
                                             "kyou-board input: button release (key)",
                                             "kyou-board input: button2 press (key)"}));
}

TEST(Req003_HostKey, TitleShowsTheLed) {
    setenv("SDL_VIDEODRIVER", "dummy", 1);
    SdlDisplay sdl;
    ASSERT_EQ(sdl.error(), "");
    EXPECT_EQ(sdl.title(), "kyou-board");
    kyou::host::TitleLed led(sdl);
    led.set(true);
    EXPECT_EQ(sdl.title(), "kyou-board (LED on)");
    led.set(false);
    EXPECT_EQ(sdl.title(), "kyou-board (LED off)");
}
