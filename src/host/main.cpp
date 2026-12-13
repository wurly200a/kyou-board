// ホストの実行ファイル: 起動ログの 1 行と時刻(JST)を出し、SDL のウィンドウにリマインダーの画面(今日・明日の品目。REQ-001)を出す(REQ-101)。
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
#include "kyou/collection.hpp"
#include "kyou/hello.hpp"
#include "kyou/input.hpp"
#include "kyou/led.hpp"
#include "kyou/reminder.hpp"
#include "kyou/rules_data.hpp"
#include "kyou/ui/ui.hpp"

int main(int argc, char** argv) {
    std::puts(kyou::hello_message("host", KYOU_VERSION).c_str());
    // 時刻(REQ-005): ホストは PC の時計なので、起動時に同期済み
    const kyou::host::SystemClock clock;
    if (const auto now = clock.now()) std::puts(kyou::time_synced_message(*now).c_str());
    // 収集ルール(ビルド時に埋め込んだもの。ADR-0026)
    const auto rules = kyou::collection::parse_schedule(kyou::default_rules_text());
    for (const auto& line : kyou::collection::rules_log_lines(rules)) std::puts(line.c_str());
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
    kyou::reminder::View shown;
    bool first = true;
    // 250 ms ごとに画面の中身を作り、変わったときだけ描く(phase08a Step 0 の決めること 2)
    auto update = [&] {
        const auto view = kyou::reminder::make_view(rules, clock.now());
        if (!first && view == shown) return;
        ui.show(view);
        ui.refresh();
        shown = view;
        first = false;
    };
    update();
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
    Uint32 last_update = start;
    while (sdl.pump()) {
        const Uint32 t = SDL_GetTicks();
        if (seconds > 0 && t - start >= Uint32(seconds) * 1000) break;
        if (t - last_update >= 250) {
            update();
            last_update = t;
        }
        SDL_Delay(16);
    }
    std::puts("kyou-host: window closed");
    return 0;
}
