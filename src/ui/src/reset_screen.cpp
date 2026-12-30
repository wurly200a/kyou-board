#include <algorithm>
#include <string>

#include "draw.hpp"
#include "kyou/reset_hold.hpp"

namespace kyou::ui {

void draw_reset(lv_obj_t* parent, int seconds) {
    label(parent, "Wi-Fi を消します", 0, 0);
    bar(parent, 0, 14, 128, 1);
    if (seconds <= 0) {
        label(parent, "消しています", 0, 24);
        return;
    }
    label(parent, ("あと " + std::to_string(seconds) + " 秒").c_str(), 0, 18);
    // 進み具合の棒: 外枠と、過ぎた分
    constexpr int kTop = 35, kHeight = 8, kWidth = 128;
    bar(parent, 0, kTop, kWidth, 1);
    bar(parent, 0, kTop + kHeight - 1, kWidth, 1);
    bar(parent, 0, kTop, 1, kHeight);
    bar(parent, kWidth - 1, kTop, 1, kHeight);
    bar(parent, 0, kTop, std::max(1, kWidth * (ResetHold::kSeconds - seconds) / ResetHold::kSeconds), kHeight);
    label(parent, "はなすとやめます", 0, 48);
}

}  // namespace kyou::ui
