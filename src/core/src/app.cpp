#include "kyou/app.hpp"

namespace kyou::reminder {

Button button_meaning(ButtonId id) { return id == ButtonId::Second ? Button::Undo : Button::Done; }

std::string led_message(LedMode mode) {
    return mode == LedMode::Blink ? "kyou-board led: blink" : "kyou-board led: off";
}

std::string App::on_event(const ButtonEvent& event, std::optional<std::chrono::sys_seconds> now) {
    if (event.action != ButtonAction::Press) return "";
    return on_button(rules_, now, button_meaning(event.id), done_).log;
}

App::Update App::update(std::optional<std::chrono::sys_seconds> now, bool advance) {
    Update u;
    const View view = make_view(rules_, now, done_);
    if (first_ || !(view == shown_)) {
        u.redraw = view;
        shown_ = view;
        first_ = false;
    }
    if (view.led != mode_) {
        mode_ = view.led;
        u.log = led_message(mode_);
        ticks_ = 0;
        lit_ = mode_ == LedMode::Blink;  // 点滅は点灯から始める
        led_.set(lit_);
    } else if (mode_ == LedMode::Blink && advance && ++ticks_ % kBlinkTicks == 0) {
        lit_ = !lit_;
        led_.set(lit_);
    }
    return u;
}

}  // namespace kyou::reminder
