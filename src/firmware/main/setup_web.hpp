#pragma once

#include <vector>

#include "kyou/wifi_page.hpp"

namespace kyou::fw {

// 初期設定の Web サーバ(REQ-012。phase12a Step 2)。ページと /api/wifi を出す。
// 始めたあと、flow に触るのは Web サーバのタスクだけ。値(SSID・パスワード)はログに出さない。始められなければ false
bool start_setup_web(wifi::SetupFlow& flow, std::vector<wifi::Seen> networks);

// ページで保存されたか。true になったら、応答が届くのを少し待ってから再起動する
bool setup_saved();

}  // namespace kyou::fw
