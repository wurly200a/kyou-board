#pragma once

#include <chrono>

#include "kyou/clock.hpp"

namespace kyou::host {

// ホストの時刻の HAL: PC の時計(OS が合わせている前提で、いつも同期済みとみなす。phase07 Step 0 の決めること 1)
class SystemClock : public Clock {
public:
    std::optional<std::chrono::sys_seconds> now() const override {
        return std::chrono::floor<std::chrono::seconds>(std::chrono::system_clock::now());
    }
};

}  // namespace kyou::host
