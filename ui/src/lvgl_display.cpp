// LVGL の表示(I1)と DisplaySink の接続
#include <cstring>

#include "kyou/ui/ui.hpp"
#include "lvgl.h"

namespace kyou::ui {

int Frame::lit_count() const {
    int n = 0;
    for (uint8_t b : bits) n += __builtin_popcount(b);
    return n;
}

void to_ssd1306_pages(const Frame& frame, uint8_t* out) {
    for (int page = 0; page < kHeight / 8; page++)
        for (int x = 0; x < kWidth; x++) {
            uint8_t v = 0;
            for (int bit = 0; bit < 8; bit++)
                if (frame.lit(x, page * 8 + bit)) v |= 1 << bit;
            out[page * kWidth + x] = v;
        }
}

namespace {
// LVGL の I1 のバッファは先頭 8 バイトがパレット、続いて行ごとに kStride バイト(MSB が左)
constexpr std::size_t kPaletteBytes = 8;
}  // namespace

struct Ui::Impl {
    DisplaySink& sink;
    lv_display_t* disp = nullptr;
    uint8_t draw_buf[kPaletteBytes + kStride * kHeight] = {};
    Frame frame{};

    static void flush_cb(lv_display_t* d, const lv_area_t*, uint8_t* px) {
        auto* self = static_cast<Impl*>(lv_display_get_user_data(d));
        std::memcpy(self->frame.bits.data(), px + kPaletteBytes, self->frame.bits.size());
        self->sink.present(self->frame);
        lv_display_flush_ready(d);
    }
};

Ui::Ui(DisplaySink& sink) : impl_(new Impl{sink}) {
    if (!lv_is_initialized()) lv_init();
    impl_->disp = lv_display_create(kWidth, kHeight);
    lv_display_set_user_data(impl_->disp, impl_);
    lv_display_set_color_format(impl_->disp, LV_COLOR_FORMAT_I1);
    // 画面全体を 1 枚のバッファに描く(128x64x1bit = 1KB)。flush は常に画面全体
    lv_display_set_buffers(impl_->disp, impl_->draw_buf, nullptr, sizeof impl_->draw_buf,
                           LV_DISPLAY_RENDER_MODE_FULL);
    lv_display_set_flush_cb(impl_->disp, Impl::flush_cb);
}

Ui::~Ui() {
    lv_display_delete(impl_->disp);
    delete impl_;
}

void Ui::refresh() { lv_refr_now(impl_->disp); }

}  // namespace kyou::ui
