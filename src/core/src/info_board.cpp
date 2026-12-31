#include "kyou/info_board.hpp"

#include "kyou/app.hpp"

namespace kyou::info {

void Board::fill(Screen& screen, std::optional<std::chrono::sys_seconds>) const { screen.info = view_; }

}  // namespace kyou::info
