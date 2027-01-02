#include "kyou/info_board.hpp"

#include "kyou/app.hpp"

namespace kyou::info {

std::string login_url(const View& view) { return "http://" + view.name + ".local/#" + view.password; }

EnterResult Board::enter(std::optional<std::chrono::sys_seconds>) {
    if (!can_show_qr()) return {};  // 文字しか出ていない
    text_ = !text_;
    return {true, text_ ? "kyou-board info: text" : "kyou-board info: qr"};
}

void Board::fill(Screen& screen, std::optional<std::chrono::sys_seconds>) const {
    screen.info = view_;
    screen.info->qr = can_show_qr() && !text_;
}

}  // namespace kyou::info
