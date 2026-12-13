#pragma once

#include <chrono>
#include <optional>
#include <string>

// 時刻の HAL と JST(REQ-005、phase07 Step 0 の決めること 1・2)。
// ホスト = PC の時計(いつも同期済み)、QEMU と実機 = SNTP で同期するまでは未同期
namespace kyou {

// 時刻の HAL。今の時刻(UTC、秒)を返す。まだ同期していなければ nullopt
class Clock {
public:
    virtual ~Clock() = default;
    virtual std::optional<std::chrono::sys_seconds> now() const = 0;
};

// JST の日時。日本に夏時間はないので、UTC に固定の 9 時間を足す(ESP-IDF の TZ は使わない)
struct JstDateTime {
    std::chrono::year_month_day date;
    std::chrono::hh_mm_ss<std::chrono::seconds> time;
};

inline constexpr std::chrono::hours kJstOffset{9};

JstDateTime to_jst(std::chrono::sys_seconds utc);

// ログの行(3 ターゲットで同じ形):
//   "kyou-board time: synced 2026-12-13 20:21:40 JST"
std::string time_synced_message(std::chrono::sys_seconds utc);
//   "kyou-board time: not synced"
std::string time_not_synced_message();

}  // namespace kyou
