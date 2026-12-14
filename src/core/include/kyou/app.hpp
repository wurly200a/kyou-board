#pragma once

#include <chrono>
#include <optional>
#include <string>

#include "kyou/collection.hpp"
#include "kyou/input.hpp"
#include "kyou/led.hpp"
#include "kyou/reminder.hpp"

// アプリのループの中身(phase08b Step 0 の決めること 3・4)。ホストとファームウェアで同じにするため core に置く。
// 各ターゲットは kTickMs ごとに update を呼び、ボタンのイベントが来たら on_event のあとに update(advance = false) を呼ぶ。
// LVGL・LED に触るのは、呼んだタスクだけ
namespace kyou::reminder {

// 物理ボタンの意味。First(SW1・BOOT・Space・"btn")= 済み、Second(SW2・Backspace・"btn2")= 取り消し。
// 実機で使ってから入れ替えやすいよう、ここ 1 か所に書く(phase08 の Addendum)
Button button_meaning(ButtonId id);

// LED のモードが変わったときのログの行: "kyou-board led: blink" / "kyou-board led: off"
std::string led_message(LedMode mode);

class App {
public:
    static constexpr int kTickMs = 250;
    static constexpr int kBlinkTicks = 2;  // 2 刻み(0.5 秒)ごとに点灯・消灯を入れ替える

    App(const collection::ParseResult& rules, Led& led) : rules_(rules), led_(led) {}

    // 押下だけを扱い、「済み」の状態を変える。ログの行を返す(解放は空)
    std::string on_event(const ButtonEvent& event, std::optional<std::chrono::sys_seconds> now);

    struct Update {
        std::optional<View> redraw;  // 画面の中身が変わった(最初の 1 回を含む)ときだけ
        std::string log;             // LED のモードが変わったときの行。なければ空
    };
    // advance = false のときは点滅を進めない(ボタンの直後の描き直し)
    Update update(std::optional<std::chrono::sys_seconds> now, bool advance = true);

    const DoneState& done() const { return done_; }

private:
    const collection::ParseResult& rules_;
    Led& led_;
    DoneState done_;
    View shown_;
    bool first_ = true;
    LedMode mode_ = LedMode::Off;  // LED は消えた状態から始める(ログは出さない)
    int ticks_ = 0;
    bool lit_ = false;
};

}  // namespace kyou::reminder
