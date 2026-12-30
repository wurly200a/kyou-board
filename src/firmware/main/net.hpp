#pragma once

#include <string>
#include <vector>

#include "kyou/clock.hpp"
#include "kyou/wifi_page.hpp"

namespace kyou::fw {

// ネットワークと時刻(REQ-005、phase07 Step 3)。
//   QEMU: open_eth(DHCP)でつなぎ、コンテナの中の SNTP サーバ(QEMU から 10.0.2.2)で同期する
//   実機: 準備だけ。Wi-Fi は、下の関数で本体の設定に従って使う(run_setup。REQ-012)。SNTP は外のサーバ(ntp.nict.jp、pool.ntp.org)
// ログ: "kyou-board net: ..."、"kyou-board time: synced ... JST"、起動から 30 秒で同期していなければ "kyou-board time: not synced"
void start_network_and_time(bool on_qemu);

// 起動してから、IP を得たことがあるか
bool has_ip();

// ここから実機だけ。名前(SSID)とパスワードはログに出さない(REQ-110)

// 家の Wi-Fi につなぐ。切れても、つながらなくても、つなぎ直しを続ける
void connect_wifi(const std::string& ssid, const std::string& password);
// つながらなかった理由。分からなければ Unknown
wifi::Failure wifi_failure();

// Wi-Fi を起動して、周りの Wi-Fi を 1 回探す(約 2 秒待つ)。失敗したら空。アクセスポイントになる前に呼ぶ
std::vector<wifi::Seen> scan_wifi();
// MAC アドレスから作る、アクセスポイントの名前
std::string access_point_name();
// アクセスポイントになる。アドレスは 192.168.4.1
void start_access_point(const std::string& name, const std::string& password);
// アクセスポイントに、つながっている端末があるか
bool phone_joined();

// 時刻の HAL の実装: SNTP で同期するまでは nullopt
const Clock& clock();

}  // namespace kyou::fw
