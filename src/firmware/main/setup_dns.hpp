#pragma once

#include <array>
#include <cstdint>

namespace kyou::fw {

// 初期設定の間の DNS(REQ-012。phase12a Step 4)。どの名前にも address を返すタスクを始める。始められなくても、
// 画面のアドレスを開けば設定できるので、ログに残すだけ
void start_setup_dns(std::array<std::uint8_t, 4> address);

}  // namespace kyou::fw
