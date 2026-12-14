#pragma once

namespace kyou {

// LED の HAL(点ける・消すだけ)。実機は GPIO、ホストはウィンドウのタイトル、QEMU は何もしない。
// 点滅とログはアプリ(kyou::reminder::App)が行う(phase08b)
class Led {
public:
    virtual ~Led() = default;
    virtual void set(bool on) = 0;
};

}  // namespace kyou
