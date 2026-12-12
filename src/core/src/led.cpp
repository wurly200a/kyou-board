#include "kyou/led.hpp"

namespace kyou {

std::string led_message(bool on) { return on ? "kyou-board led: on" : "kyou-board led: off"; }

void LedToggle::on_event(const ButtonEvent& event) {
    if (event.action != ButtonAction::Press) return;
    on_ = !on_;
    led_.set(on_);
}

}  // namespace kyou
