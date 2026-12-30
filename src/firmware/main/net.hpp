#pragma once

#include "kyou/clock.hpp"

namespace kyou::fw {

// ネットワークと時刻(REQ-005、phase07 Step 3)。
//   QEMU: open_eth(DHCP)でつなぎ、コンテナの中の SNTP サーバ(QEMU から 10.0.2.2)で同期する
//   実機: Wi-Fi(認証情報はビルド時に .env.local から。なければネットワークなし。ADR-0024)。SNTP は外のサーバ(ntp.nict.jp、pool.ntp.org)
// ログ: "kyou-board net: ..."、"kyou-board time: synced ... JST"、起動から 30 秒で同期していなければ "kyou-board time: not synced"
void start_network_and_time(bool on_qemu);

// 起動してから、IP を得たことがあるか
bool has_ip();

// 時刻の HAL の実装: SNTP で同期するまでは nullopt
const Clock& clock();

}  // namespace kyou::fw
