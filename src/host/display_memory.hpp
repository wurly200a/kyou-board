#pragma once

#include "kyou/ui/display.hpp"

namespace kyou::host {

// ホストのメモリに最後の画面を持つだけの表示(単体テストと画面スナップショット用)
class MemoryDisplay : public ui::DisplaySink {
public:
    void present(const ui::Frame& frame) override {
        last = frame;
        presents++;
    }
    void set_on(bool v) override { on = v; }
    ui::Frame last;
    bool on = true;
    int presents = 0;
};

}  // namespace kyou::host
