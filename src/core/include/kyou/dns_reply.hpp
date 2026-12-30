#pragma once

#include <array>
#include <cstdint>
#include <span>
#include <vector>

namespace kyou {

// 初期設定の間、どの名前を聞かれても本体のアドレスを返す(スマートフォンでページが自動で開くように。REQ-012。phase12a Step 4)。
// 受けた DNS の問い合わせ 1 つから、返すバイト列を作る。IPv4 のアドレス(A)以外の問い合わせには「答えはない」と返す。
// 問い合わせでないもの・壊れたものは空(何も返さない)
std::vector<std::uint8_t> dns_reply(std::span<const std::uint8_t> query, std::array<std::uint8_t, 4> address);

}  // namespace kyou
