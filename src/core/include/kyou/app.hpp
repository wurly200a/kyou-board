#pragma once

#include <chrono>
#include <optional>
#include <string>

#include "kyou/collection.hpp"
#include "kyou/input.hpp"
#include "kyou/led.hpp"
#include "kyou/reminder.hpp"
#include "kyou/storage.hpp"

// アプリのループの中身(phase08b Step 0 の決めること 3・4)。ホストとファームウェアで同じにするため core に置く。
// 各ターゲットは kTickMs ごとに update を呼び、ボタンのイベントが来たら on_event のあとに update(advance = false) を呼ぶ。
// LVGL・LED に触るのは、呼んだタスクだけ
namespace kyou::reminder {

// LED のモードが変わったときのログの行: "kyou-board led: blink" / "kyou-board led: off"
std::string led_message(LedMode mode);

class App {
public:
    static constexpr int kTickMs = 250;
    static constexpr int kBlinkTicks = 2;  // 2 刻み(0.5 秒)ごとに点灯・消灯を入れ替える
    // 知らせか「済み」が変わってから、Enter を受けない刻みの数(1 秒以上。二度押しですぐ取り消さない。phase11a Step 0 の決めること 4)
    static constexpr int kEnterHoldTicks = 5;

    // storage があれば「済み」を復元し、変わったときだけ書く(REQ-006)。nullptr なら保存しない(再起動で消える)
    App(const collection::ParseResult& rules, Led& led, Storage* storage = nullptr);

    // 復元の結果のログの行("kyou-board storage: restored done 2026-12-17" など)。storage がなければ空
    const std::string& storage_log() const { return storage_log_; }

    // Enter の押下で「済み」と取り消しを切り替える。ログの行を返す(解放と − / + は空。保存に失敗したら 2 行)
    std::string on_event(const ButtonEvent& event, std::optional<std::chrono::sys_seconds> now);

    struct Update {
        std::optional<View> redraw;  // 画面の中身が変わった(最初の 1 回を含む)ときだけ
        std::string log;             // LED のモードが変わったときの行。なければ空
    };
    // advance = false のときは刻みを進めない(点滅と、Enter を受けない間。ボタンの直後の描き直し)
    Update update(std::optional<std::chrono::sys_seconds> now, bool advance = true);

    const DoneState& done() const { return done_; }

private:
    const collection::ParseResult& rules_;
    Led& led_;
    Storage* storage_;
    std::string storage_log_;
    DoneState done_;
    View shown_;
    bool first_ = true;
    LedMode mode_ = LedMode::Off;  // LED は消えた状態から始める(ログは出さない)
    int ticks_ = 0;
    bool lit_ = false;
    int enter_hold_ = 0;  // Enter を受けない残りの刻み
};

}  // namespace kyou::reminder
