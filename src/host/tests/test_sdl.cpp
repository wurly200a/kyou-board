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

// REQ-020: 消すと真っ黒になり、消えている間に描いたものが、点けると出る
TEST(Req020_SdlWindow, TurnsBlackAndBack) {
    setenv("SDL_VIDEODRIVER", "dummy", 1);
    SdlDisplay sdl(4);
    ASSERT_EQ(sdl.error(), "");
    sdl.set_on(false);
    kyou::ui::Frame frame;
    frame.bits[0] = 0x80;
    sdl.present(frame);
    EXPECT_EQ(sdl.pixel(0, 0), SdlDisplay::kDark);
    sdl.set_on(true);
    EXPECT_EQ(sdl.pixel(0, 0), SdlDisplay::kLit);
}

static void push_key(Uint32 type, bool repeat = false, SDL_Keycode key = SDLK_RETURN) {
    SDL_Event e{};
    e.type = type;
    e.key.keysym.sym = key;
    e.key.repeat = repeat ? 1 : 0;
    ASSERT_EQ(SDL_PushEvent(&e), 1) << SDL_GetError();
}

// REQ-007: ホストではキー入力で同じ操作ができる(← / → / Enter = − / + / Enter。押下・解放がイベントになる)
TEST(Req007_HostKey, ArrowsAndEnterBecomeButtonEvents) {
    setenv("SDL_VIDEODRIVER", "dummy", 1);
    SdlDisplay sdl;
    ASSERT_EQ(sdl.error(), "");
    std::vector<std::string> got;
    sdl.on_button = [&got](const kyou::ButtonEvent& e) { got.push_back(kyou::input_message(e)); };
    push_key(SDL_KEYDOWN);
    push_key(SDL_KEYDOWN, true);  // キーの自動の繰り返しは無視する
    push_key(SDL_KEYUP);
    push_key(SDL_KEYDOWN, false, SDLK_LEFT);
    push_key(SDL_KEYDOWN, false, SDLK_RIGHT);
    push_key(SDL_KEYDOWN, false, SDLK_SPACE);  // ほかのキーは無視する
    EXPECT_TRUE(sdl.pump());
    EXPECT_EQ(got, (std::vector<std::string>{"kyou-board input: enter press (key)",
                                             "kyou-board input: enter release (key)",
                                             "kyou-board input: minus press (key)",
                                             "kyou-board input: plus press (key)"}));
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
