#include <gtest/gtest.h>

#include "display_memory.hpp"
#include "kyou/ui/ui.hpp"

using kyou::host::MemoryDisplay;
using kyou::ui::kHeight;
using kyou::ui::kWidth;
using kyou::ui::Ui;

namespace {
kyou::ui::Frame render_placeholder(std::string_view version, int* presents = nullptr) {
    MemoryDisplay mem;
    Ui ui(mem);
    ui.show_placeholder(version);
    ui.refresh();
    if (presents) *presents = mem.presents;
    return mem.last;
}
}  // namespace

// REQ-111: 画面のスナップショットの元になる 1bit のフレームが、LVGL から HAL に渡る
TEST(Req111_Framebuffer, PlaceholderReachesTheSink) {
    int presents = 0;
    const auto f = render_placeholder("0.1.0", &presents);
    EXPECT_EQ(presents, 1);
    // 1px の枠が四隅と辺に点灯している
    EXPECT_TRUE(f.lit(0, 0));
    EXPECT_TRUE(f.lit(kWidth - 1, 0));
    EXPECT_TRUE(f.lit(0, kHeight - 1));
    EXPECT_TRUE(f.lit(kWidth - 1, kHeight - 1));
    EXPECT_TRUE(f.lit(kWidth / 2, 0));
    // 文字のない右下の内側は消灯
    EXPECT_FALSE(f.lit(kWidth - 10, kHeight - 10));
    // 枠(128*2 + 62*2 = 380 px)より多く、画面の半分より少ない
    EXPECT_GT(f.lit_count(), 380);
    EXPECT_LT(f.lit_count(), kWidth * kHeight / 2);
}

// REQ-111: 同じ入力からは同じフレーム(スナップショットが決定的)
TEST(Req111_Framebuffer, SameInputSameFrame) {
    EXPECT_EQ(render_placeholder("0.1.0").bits, render_placeholder("0.1.0").bits);
}

// 版が変われば画面も変わる(内容が描かれていることの確認)
TEST(Req111_Framebuffer, VersionIsDrawn) {
    EXPECT_NE(render_placeholder("0.1.0").bits, render_placeholder("0.2.0").bits);
}
