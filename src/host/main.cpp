// ホストの実行ファイル: 起動ログの 1 行と時刻(JST)を出し、SDL のウィンドウに画面を出す(REQ-101)。
// Space がボタン(押すたびに LED の代わりのタイトルとログが変わる。phase05a)
//   kyou-host [--seconds N]   N 秒で閉じる(既定は、ウィンドウを閉じるか Esc まで)
// 画面のない環境(DISPLAY なし、CI など)ではウィンドウを開かずに終わる
#include <SDL.h>

#include <cstdio>
#include <cstdlib>
#include <cstring>

#include "clock_system.hpp"
#include "display_sdl.hpp"
#include "kyou/clock.hpp"
#include "kyou/hello.hpp"
#include "kyou/input.hpp"
#include "kyou/led.hpp"
#include "kyou/ui/ui.hpp"

int main(int argc, char** argv) {
    std::puts(kyou::hello_message("host", KYOU_VERSION).c_str());
    // 時刻(REQ-005): ホストは PC の時計なので、起動時に同期済み
    const kyou::host::SystemClock clock;
    if (const auto now = clock.now()) std::puts(kyou::time_synced_message(*now).c_str());
    std::fflush(stdout);

    int seconds = 0;
    for (int i = 1; i < argc; i++)
        if (std::strcmp(argv[i], "--seconds") == 0 && i + 1 < argc) seconds = std::atoi(argv[++i]);

    kyou::host::SdlDisplay sdl;
    if (!sdl.error().empty()) {
        std::printf("kyou-host: no window (%s)\n", sdl.error().c_str());
        return 0;
    }
    // 画面のない環境では SDL が見えないドライバ(offscreen・dummy)を選ぶことがある。
    // SDL_VIDEODRIVER で明示的に頼まれたとき以外は、ウィンドウなしとして終わる
    const char* driver = SDL_GetCurrentVideoDriver();
    const bool invisible = driver && (std::strcmp(driver, "offscreen") == 0 || std::strcmp(driver, "dummy") == 0);
    if (invisible && !std::getenv("SDL_VIDEODRIVER")) {
        std::printf("kyou-host: no window (no display; SDL video driver: %s)\n", driver);
        return 0;
    }
    kyou::ui::Ui ui(sdl);
    ui.show_placeholder(KYOU_VERSION);
    ui.refresh();
    kyou::host::TitleLed led(sdl);
    kyou::LedToggle toggle(led);
    sdl.on_button = [&toggle](kyou::ButtonAction action) {
        const kyou::ButtonEvent event{action, kyou::InputSource::Key};
        std::puts(kyou::input_message(event).c_str());
        std::fflush(stdout);
        toggle.on_event(event);
    };
    std::printf("kyou-host: window open (SDL video driver: %s; Space = button; close it or press Esc to quit)\n", driver);
    std::fflush(stdout);

    const Uint32 start = SDL_GetTicks();
    while (sdl.pump()) {
        if (seconds > 0 && SDL_GetTicks() - start >= Uint32(seconds) * 1000) break;
        SDL_Delay(16);
    }
    std::puts("kyou-host: window closed");
    return 0;
}
