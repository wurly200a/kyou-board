// ホストの実行ファイル: 起動ログの 1 行と時刻(JST)を出し、SDL のウィンドウにリマインダーの画面(今日・明日の品目。REQ-001)を出す(REQ-101)。
// ← / → / Enter = 本体の − / + / Enter。Enter で「済み」と取り消し。前の晩・当日の朝の知らせの間は、LED の代わりにタイトルが点滅する(REQ-002、REQ-003。phase08b)
//   kyou-host [--seconds N] [--state-dir DIR]
//     --seconds N       N 秒で閉じる(既定は、ウィンドウを閉じるか Esc まで)
//     --state-dir DIR   「済み」を DIR に保存し、ゴミ出しの表も DIR から読み、次に起動したときに復元する(REQ-006。既定は保存しない)
//   環境変数 KYOU_GOHAN_MOCK_URL(http://127.0.0.1:8080 など)があれば、模擬サーバから go-han の予定を取り、画面と知らせを足す(phase11b)
// 画面のない環境(DISPLAY なし、CI など)ではウィンドウを開かずに終わる
#include <SDL.h>

#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <optional>
#include <utility>
#include <vector>

#include "clock_system.hpp"
#include "display_sdl.hpp"
#include "gohan_http.hpp"
#include "kyou/app.hpp"
#include "kyou/clock.hpp"
#include "kyou/collection.hpp"
#include "kyou/hello.hpp"
#include "kyou/input.hpp"
#include "kyou/reminder.hpp"
#include "kyou/rules_data.hpp"
#include "kyou/ui/ui.hpp"
#include "storage_file.hpp"

int main(int argc, char** argv) {
    std::puts(kyou::hello_message("host", KYOU_VERSION).c_str());
    // 時刻(REQ-005): ホストは PC の時計なので、起動時に同期済み
    const kyou::host::SystemClock clock;
    if (const auto now = clock.now()) std::puts(kyou::time_synced_message(*now).c_str());

    int seconds = 0;
    std::optional<kyou::host::FileStorage> storage;
    for (int i = 1; i < argc; i++) {
        if (std::strcmp(argv[i], "--seconds") == 0 && i + 1 < argc) seconds = std::atoi(argv[++i]);
        else if (std::strcmp(argv[i], "--state-dir") == 0 && i + 1 < argc) storage.emplace(argv[++i]);
    }
    // ゴミ出しの表と知らせる時刻(REQ-015)。DIR に table などのファイルがなければ、ビルド時に埋め込んだ表(ADR-0026)
    auto garbage_settings = kyou::reminder::load_settings(storage ? &*storage : nullptr,
                                                          kyou::collection::parse_schedule(kyou::default_rules_text()));
    for (const auto& line : garbage_settings.log) std::puts(line.c_str());
    std::fflush(stdout);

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
    kyou::host::TitleLed led(sdl);
    led.set(false);
    kyou::reminder::Garbage garbage(std::move(garbage_settings.settings), storage ? &*storage : nullptr);
    if (storage) std::puts(garbage.storage_log().c_str());
    // go-han(REQ-010): 模擬サーバの場所が渡されたときだけ
    const char* mock_url = std::getenv("KYOU_GOHAN_MOCK_URL");
    kyou::meals::Board meals(mock_url && storage ? &*storage : nullptr);
    kyou::info::Board info("kyou-7f3a");  // 情報の画面。PC では架空の値を出す
    info.set_address("192.168.1.23");
    info.set_password("k7m2x9pf3w");
    std::vector<kyou::Feature*> features{&garbage};
    if (mock_url) features.insert(features.begin(), &meals);  // go-han があれば、ふだんの画面にする
    kyou::App app(std::move(features), led, &info);
    Uint32 next_fetch = SDL_GetTicks();
    auto fetch = [&] {
        const auto now = clock.now();
        if (!mock_url || !now || Sint32(SDL_GetTicks() - next_fetch) < 0) return;
        auto result = kyou::host::fetch_meals(mock_url, *now);
        const bool ok = result.status == kyou::meals::Fetched::Status::Ok;
        std::puts(ok ? "kyou-host gohan: fetched" : "kyou-host gohan: failed");
        meals.receive(std::move(result), *now);
        next_fetch = SDL_GetTicks() + (ok ? 10 : 5) * 1000;  // 手元の確認用なので、本体(5 分・1 分)より短い
    };
    fetch();
    // 250 ms ごとに画面の中身を作り、変わったときだけ描く。LED のモードが変わったらログに 1 行(phase08a・08b)
    auto update = [&](bool advance) {
        const auto u = app.update(clock.now(), advance);
        if (u.redraw) {
            ui.show(*u.redraw);
            ui.refresh();
        }
        if (u.screen_on) sdl.set_on(*u.screen_on);
        if (!u.log.empty()) std::puts(u.log.c_str());
        std::fflush(stdout);
    };
    update(true);
    sdl.on_button = [&](const kyou::ButtonEvent& event) {
        std::puts(kyou::input_message(event).c_str());
        if (const auto log = app.on_event(event, clock.now()); !log.empty()) std::puts(log.c_str());
        update(false);  // 押したらすぐ描き直す
    };
    std::printf(
        "kyou-host: window open (SDL video driver: %s; the screen turns off after 1 minute, any button turns it on; Enter = done / undo, Left = minus, Right = plus; close it or press Esc to quit)\n",
        driver);
    std::fflush(stdout);

    const Uint32 start = SDL_GetTicks();
    Uint32 last_update = start;
    while (sdl.pump()) {
        const Uint32 t = SDL_GetTicks();
        if (seconds > 0 && t - start >= Uint32(seconds) * 1000) break;
        if (t - last_update >= kyou::App::kTickMs) {
            fetch();
            update(true);
            last_update = t;
        }
        SDL_Delay(16);
    }
    std::puts("kyou-host: window closed");
    return 0;
}
