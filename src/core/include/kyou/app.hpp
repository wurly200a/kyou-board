#pragma once

#include <chrono>
#include <optional>
#include <string>
#include <vector>

#include "kyou/garbage.hpp"
#include "kyou/info_board.hpp"
#include "kyou/input.hpp"
#include "kyou/led.hpp"
#include "kyou/meals_board.hpp"
#include "kyou/notice.hpp"
#include "kyou/page.hpp"
#include "kyou/reminder.hpp"
#include "kyou/reset_hold.hpp"
#include "kyou/weather_board.hpp"

// アプリのループの中身(phase08b Step 0 の決めること 3・4、phase11a Step 0 の決めること 7)。ホストとファームウェアで同じにするため core に置く。
// 各ターゲットは kTickMs ごとに update を呼び、ボタンのイベントが来たら on_event のあとに update(advance = false) を呼ぶ。
// LVGL・LED に触るのは、呼んだタスクだけ
namespace kyou {

// 画面に出すもの
struct Screen {
    reminder::View garbage;    // ゴミ出しの画面。下の meals・weather・info・reset_seconds がないとき、これを描く
    std::optional<Band> band;  // 知らせ。どの画面でも下に重ねる
    std::size_t page = 0;      // 今の画面。0 はふだんの画面
    std::optional<meals::View> meals = std::nullopt;  // go-han の画面。選ばれているときだけ入り、ゴミ出しの代わりに描く
    std::optional<weather::View> weather = std::nullopt;  // 天気の画面。選ばれているときだけ入り、ゴミ出しの代わりに描く
    std::optional<info::View> info = std::nullopt;    // 情報の画面。選ばれているときだけ入り、ゴミ出しの代わりに描く
    // 初期設定に戻す長押しの途中(REQ-013)。残りの秒(0 = 消している)。あれば、ほかの中身の代わりに描く
    std::optional<int> reset_seconds = std::nullopt;
    bool operator==(const Screen&) const = default;
};

// 画面を消した・点けたときのログの行: "kyou-board screen: off" / "kyou-board screen: on"
std::string screen_message(bool on);

// LED が変わったときのログの行: "kyou-board led: blink" / "kyou-board led: off"
std::string led_message(bool blink);

class App {
public:
    static constexpr int kTickMs = 250;
    static constexpr int kBlinkTicks = 2;  // 2 刻み(0.5 秒)ごとに点灯・消灯を入れ替える
    // 先頭の知らせか「済み」が変わってから、Enter を受けない刻みの数(1 秒以上。二度押しですぐ取り消さない・
    // 次の知らせを読む前に確認しない。phase11a Step 0 の決めること 4)
    static constexpr int kEnterHoldTicks = 5;
    static constexpr int kPageReturnTicks = 30 * 1000 / kTickMs;  // 30 秒操作がなければ、ふだんの画面に戻る(情報の画面は、消灯と同じ 1 分)

    static constexpr int kScreenOffTicks = 60 * 1000 / kTickMs;   // 起動か最後のボタンから 1 分で、画面を消す(REQ-020)

    // features: 有効な機能。この順に画面になり、先頭がふだんの画面(起動したときと、30 秒で戻る先)。
    // info: 情報の画面。あれば、いつもいちばん後ろに足す。features が空なら、これがふだんの画面になる。両方ないことはない
    App(std::vector<Feature*> features, Led& led, Feature* info = nullptr);

    // − と + を一緒に 5 秒押して、Wi-Fi の設定を消す操作を受ける(REQ-013)。既定では受けない
    void enable_reset() { reset_enabled_ = true; }

    // 画面が消えているときの押下は、どのボタンでも画面を点けるだけ(「済み」・確認・切り替えをしない。REQ-020)。
    // Enter の押下: 知らせが出ていれば先頭の知らせを確認し、なければ今の画面の機能に渡す。
    // − / + の押下: 前・次の画面へ。ログの行を返す(解放と、何も変わらないときは空)
    std::string on_event(const ButtonEvent& event, std::optional<std::chrono::sys_seconds> now);

    struct Update {
        std::optional<Screen> redraw;  // 画面の中身が変わった(最初の 1 回を含む)ときだけ
        std::optional<bool> screen_on;  // 画面を点ける(true)・消す(false)とき。redraw を描いてから従う
        bool reset = false;  // 長押しが済んだ(1 回だけ)。呼んだ側が Wi-Fi の設定を消して再起動する
        std::string log;               // 画面を消したとき・LED が変わったとき・画面が自動で戻ったとき・機能からの行(改行で区切る)。なければ空
    };
    // advance = false のときは刻みを進めない(点滅、Enter を受けない間、画面が戻るまで。ボタンの直後の描き直し)
    Update update(std::optional<std::chrono::sys_seconds> now, bool advance = true);

    // 1 分たったのと同じにする(次に刻みを進めたときに消える)。QEMU の UART のコマンド "screen off" 用
    void expire_screen() { idle_ticks_ = kScreenOffTicks; }

    // 別の画面を出したあとに呼ぶ。次の update で、中身が同じでも描き直す
    void redraw() { shown_.reset(); }

private:
    struct Pending {
        Feature* owner;
        Notice notice;
    };
    // 今の知らせを優先順に並べる。同じ種類は、機能が出した順
    std::vector<Pending> pending(std::optional<std::chrono::sys_seconds> now) const;
    std::string page_message() const;  // "kyou-board page: 2/3"

    std::vector<Feature*> features_;  // 画面の並びと同じ順
    PageRing pages_;
    ResetHold hold_;
    bool reset_enabled_ = false;
    bool reset_told_ = false;
    Led& led_;
    std::optional<Screen> shown_;
    std::optional<Notice> front_;  // 前の update での先頭の知らせ
    bool blink_ = false;           // LED は消えた状態から始める(ログは出さない)
    int ticks_ = 0;
    bool lit_ = false;
    int enter_hold_ = 0;  // Enter を受けない残りの刻み
    bool band_shown_ = true;  // 前の update での画面が、帯を重ねる画面だったか
    std::size_t page_told_ = 0;  // 前の update での画面
    int idle_ticks_ = 0;       // 起動か最後のボタンからの刻み
    bool screen_on_ = true;
    bool screen_told_ = true;  // 最後に update で伝えた状態
};

}  // namespace kyou
