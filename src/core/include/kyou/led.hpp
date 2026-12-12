#pragma once

#include <string>

#include "kyou/input.hpp"

namespace kyou {

// LED の HAL(点ける・消すだけ)。実機は GPIO、ホストと QEMU は代わりにログなどに出す
class Led {
public:
    virtual ~Led() = default;
    virtual void set(bool on) = 0;
};

// LED の代わりに出すログの行: "kyou-board led: on" / "kyou-board led: off"
std::string led_message(bool on);

// 確かめるための動き(phase05a): 押下のたびに LED を反転する。解放では変えない
class LedToggle {
public:
    explicit LedToggle(Led& led) : led_(led) {}
    void on_event(const ButtonEvent& event);
    bool on() const { return on_; }

private:
    Led& led_;
    bool on_ = false;
};

}  // namespace kyou
