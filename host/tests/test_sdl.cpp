#include <gtest/gtest.h>

#include <cstdlib>

#include "display_sdl.hpp"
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
