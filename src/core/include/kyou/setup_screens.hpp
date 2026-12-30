#pragma once

#include <optional>
#include <string>

#include "kyou/input.hpp"
#include "kyou/wifi_setup.hpp"

// 初期設定の間の画面(REQ-012。phase12a Step 3)。アプリの画面(kyou::App)の代わりに出す。
// 刻みは App と同じ 250 ms。電波・Web サーバ・保存には触らない。名前とパスワードはログに出さない
namespace kyou::wifi {

struct SetupView {
    enum class Kind {
        Join,        // スマートフォンを本体につなぐ案内: QR コードと、名前・パスワード
        Open,        // つながった。ブラウザで開くアドレス
        Connecting,  // 保存した Wi-Fi につないで確かめている
        Failed,      // つながらなかった。見逃さないように、ボタンを押すか、スマートフォンがつながるまで出しておく
    };
    Kind kind = Kind::Join;
    std::string name;      // Join は本体の名前、Connecting は家の Wi-Fi の名前
    std::string password;  // Join のときの、本体のパスワード
    Failure failure = Failure::Unknown;  // Failed のときの理由
    bool operator==(const SetupView&) const = default;
};

class SetupScreens {
public:
    static constexpr int kTicksPerSecond = 4;
    static constexpr int kScreenOffSeconds = 10 * 60;  // 最後のボタンか、スマートフォンがつながってから

    // settings は起動したときの状態。Trying なら Connecting、Failed なら Failed、ほかは Join から始める
    SetupScreens(const Settings& settings, std::string ap_name, std::string device_password);

    // スマートフォンが本体につながった・離れた
    void set_joined(bool joined);
    // どのボタンの押下も同じ: 消えていれば点けるだけ。点いていて Failed なら Join に進む。ほかは何もしない
    void on_event(const ButtonEvent& event);

    struct Update {
        std::optional<SetupView> redraw;  // 中身が変わったときだけ(最初の 1 回を含む)
        std::optional<bool> screen_on;    // 点ける・消すとき
        std::string log;                  // "kyou-board setup: screen join" など。なければ空
    };
    Update update(bool advance = true);

private:
    void light();

    std::string ap_name_, device_password_, ssid_;
    bool trying_;
    bool failed_;  // Failed をまだ見ていない
    Failure failure_;
    bool joined_ = false;
    int idle_ticks_ = 0;
    bool on_ = true, told_on_ = true;
    std::optional<SetupView> shown_;
};

}  // namespace kyou::wifi
