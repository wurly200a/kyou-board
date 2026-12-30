#include "kyou/reset_hold.hpp"

namespace kyou {

ResetHold::Change ResetHold::on_event(const ButtonEvent& event) {
    if (event.id == ButtonId::Enter || done()) return Change::None;
    bool& mine = event.id == ButtonId::Minus ? minus_ : plus_;
    const bool other = event.id == ButtonId::Minus ? plus_ : minus_;
    mine = event.action == ButtonAction::Press;
    if (mine && !other) alone_ticks_ = 0;
    if (mine && other) together_ = alone_ticks_ <= kTogetherSeconds * kTicksPerSecond;
    if (both()) return Change::None;
    const bool cancelled = shown();
    ticks_ = 0;
    return cancelled ? Change::Cancelled : Change::None;
}

ResetHold::Change ResetHold::tick() {
    if (minus_ != plus_) alone_ticks_++;
    if (!both() || done()) return Change::None;
    const bool before = shown();
    ticks_++;
    return shown() && !before ? Change::Shown : Change::None;
}

}  // namespace kyou
