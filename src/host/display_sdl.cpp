#include "display_sdl.hpp"

#include <SDL.h>

#include <cstdio>
#include <vector>

namespace kyou::host {

struct SdlDisplay::Impl {
    int scale = 4;
    SDL_Window* window = nullptr;
    SDL_Renderer* renderer = nullptr;
    SDL_Texture* texture = nullptr;
    ui::Frame frame;  // 最後に渡された画面
    bool on = true;
    std::vector<uint32_t> pixels;  // 128x64、ARGB8888(拡大は SDL_RenderCopy で行う)
};

SdlDisplay::SdlDisplay(int scale, const char* title) : impl_(std::make_unique<Impl>()) {
    impl_->scale = scale;
    impl_->pixels.assign(ui::kWidth * ui::kHeight, 0xFF000000u | kDark);
    if (SDL_Init(SDL_INIT_VIDEO) != 0) {
        error_ = SDL_GetError();
        return;
    }
    // 1 画素を拡大したときにぼかさない
    SDL_SetHint(SDL_HINT_RENDER_SCALE_QUALITY, "0");
    impl_->window = SDL_CreateWindow(title, SDL_WINDOWPOS_UNDEFINED, SDL_WINDOWPOS_UNDEFINED,
                                     ui::kWidth * scale, ui::kHeight * scale, 0);
    if (impl_->window) impl_->renderer = SDL_CreateRenderer(impl_->window, -1, SDL_RENDERER_SOFTWARE);
    if (impl_->renderer)
        impl_->texture = SDL_CreateTexture(impl_->renderer, SDL_PIXELFORMAT_ARGB8888,
                                           SDL_TEXTUREACCESS_STREAMING, ui::kWidth, ui::kHeight);
    if (!impl_->texture) error_ = SDL_GetError();
}

SdlDisplay::~SdlDisplay() {
    if (impl_->texture) SDL_DestroyTexture(impl_->texture);
    if (impl_->renderer) SDL_DestroyRenderer(impl_->renderer);
    if (impl_->window) SDL_DestroyWindow(impl_->window);
    SDL_Quit();
}

void SdlDisplay::present(const ui::Frame& frame) {
    impl_->frame = frame;
    draw();
}

void SdlDisplay::set_on(bool on) {
    impl_->on = on;
    draw();
}

void SdlDisplay::draw() {
    for (int y = 0; y < ui::kHeight; y++)
        for (int x = 0; x < ui::kWidth; x++)
            impl_->pixels[y * ui::kWidth + x] = 0xFF000000u | (impl_->on && impl_->frame.lit(x, y) ? kLit : kDark);
    if (!error_.empty()) return;
    SDL_UpdateTexture(impl_->texture, nullptr, impl_->pixels.data(), ui::kWidth * sizeof(uint32_t));
    SDL_RenderClear(impl_->renderer);
    SDL_RenderCopy(impl_->renderer, impl_->texture, nullptr, nullptr);
    SDL_RenderPresent(impl_->renderer);
}

bool SdlDisplay::pump() {
    SDL_Event e;
    while (SDL_PollEvent(&e)) {
        if (e.type == SDL_QUIT) return false;
        if (e.type == SDL_KEYDOWN && e.key.keysym.sym == SDLK_ESCAPE) return false;
        if ((e.type == SDL_KEYDOWN || e.type == SDL_KEYUP) && !e.key.repeat && on_button) {
            const auto key = e.key.keysym.sym;
            const ButtonAction action = e.type == SDL_KEYDOWN ? ButtonAction::Press : ButtonAction::Release;
            if (key == SDLK_LEFT) on_button({action, InputSource::Key, ButtonId::Minus});
            if (key == SDLK_RIGHT) on_button({action, InputSource::Key, ButtonId::Plus});
            if (key == SDLK_RETURN || key == SDLK_KP_ENTER) on_button({action, InputSource::Key, ButtonId::Enter});
        }
        // 隠れたあとなどの再描画
        if (e.type == SDL_WINDOWEVENT && e.window.event == SDL_WINDOWEVENT_EXPOSED && impl_->renderer) {
            SDL_RenderClear(impl_->renderer);
            SDL_RenderCopy(impl_->renderer, impl_->texture, nullptr, nullptr);
            SDL_RenderPresent(impl_->renderer);
        }
    }
    return true;
}

void SdlDisplay::set_title(const std::string& title) {
    if (impl_->window) SDL_SetWindowTitle(impl_->window, title.c_str());
}

std::string SdlDisplay::title() const { return impl_->window ? SDL_GetWindowTitle(impl_->window) : ""; }

void TitleLed::set(bool on) {
    display_.set_title(on ? "kyou-board (LED on)" : "kyou-board (LED off)");
}

uint32_t SdlDisplay::pixel(int x, int y) const {
    // ウィンドウ上の (x, y) は、拡大前の (x / scale, y / scale)
    uint32_t v = 0;
    if (impl_->renderer) {
        SDL_Rect r{x, y, 1, 1};
        if (SDL_RenderReadPixels(impl_->renderer, &r, SDL_PIXELFORMAT_ARGB8888, &v, 4) == 0) return v & 0xFFFFFF;
    }
    return impl_->pixels[(y / impl_->scale) * ui::kWidth + x / impl_->scale] & 0xFFFFFF;
}

}  // namespace kyou::host
