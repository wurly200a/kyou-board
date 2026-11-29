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
    ui::Frame last;
    int presents = 0;
};

}  // namespace kyou::host
