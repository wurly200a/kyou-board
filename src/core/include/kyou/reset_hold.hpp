#pragma once

#include "kyou/input.hpp"

namespace kyou {

// − と + を一緒に 5 秒押し続けたことを見つける(初期設定に戻す操作。REQ-013。phase12a Step 5)。
// 刻みは kyou::App と同じ 250 ms。片方だけの長押しや、短い押下では何も起きない。
// 2 つを kTogetherSeconds 以内に続けて押したときだけ数える。離したイベントを取りこぼしても、あとの 1 回の押下で消えないようにするため
class ResetHold {
public:
    static constexpr int kTicksPerSecond = 4;
    static constexpr int kSeconds = 5;      // 押し続ける長さ
    static constexpr int kShowSeconds = 1;  // これより長く押したら、画面に出す

    static constexpr int kTogetherSeconds = 2;

    enum class Change { None, Shown, Cancelled };
    // 押下と解放。画面に出したあとで離したら Cancelled
    Change on_event(const ButtonEvent& event);

    // 2 つを一緒に押しているか
    bool both() const { return minus_ && plus_ && together_; }
    // 1 刻み進める(押していないときも、いつも呼ぶ)。画面に出すときになったら Shown
    Change tick();

    bool shown() const { return ticks_ >= kShowSeconds * kTicksPerSecond; }
    bool done() const { return ticks_ >= kSeconds * kTicksPerSecond; }
    // 残りの秒(切り上げ)。4、3、2、1、済んだら 0
    int seconds_left() const { return kSeconds - ticks_ / kTicksPerSecond; }

private:
    bool minus_ = false, plus_ = false;
    bool together_ = false;
    int alone_ticks_ = 0;  // 片方だけを押している長さ
    int ticks_ = 0;        // 2 つを一緒に押している長さ
};

}  // namespace kyou
