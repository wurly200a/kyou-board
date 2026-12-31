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

// 今のアドレス("192.168.1.23")。つながっていなければ空
std::string ip_address();
bool has_ip();

// 本体の名前("kyou-7f3a")。実機では MAC アドレスから作る。アクセスポイントの名前と、家のネットワークでの名前(<名前>.local)に使う
std::string device_name(bool on_board);
// 家のネットワークで、<名前>.local で見つけられるようにする(mDNS。REQ-014)。つながる前に呼んでもよい
void start_name(const std::string& name);

// ここから実機だけ。名前(SSID)とパスワードはログに出さない(REQ-110)

// 家の Wi-Fi につなぐ。切れても、つながらなくても、つなぎ直しを続ける
void connect_wifi(const std::string& ssid, const std::string& password);
// つながらなかった理由。分からなければ Unknown
wifi::Failure wifi_failure();

// Wi-Fi を起動して、周りの Wi-Fi を 1 回探す(約 2 秒待つ)。失敗したら空。アクセスポイントになる前に呼ぶ
std::vector<wifi::Seen> scan_wifi();
// アクセスポイントになる。アドレスは 192.168.4.1
void start_access_point(const std::string& name, const std::string& password);
// アクセスポイントに、つながっている端末があるか
bool phone_joined();

// 時刻の HAL の実装: SNTP で同期するまでは nullopt
const Clock& clock();

}  // namespace kyou::fw
