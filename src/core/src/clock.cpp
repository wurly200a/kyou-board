#include "kyou/clock.hpp"

#include <cstdio>

namespace kyou {

using namespace std::chrono;

JstDateTime to_jst(sys_seconds utc) {
    const auto local = utc + kJstOffset;
    const auto day = floor<days>(local);
    return {year_month_day{day}, hh_mm_ss<seconds>{local - day}};
}

std::string time_synced_message(sys_seconds utc) {
    const auto jst = to_jst(utc);
    char buf[64];
    std::snprintf(buf, sizeof buf, "kyou-board time: synced %04d-%02u-%02u %02ld:%02ld:%02ld JST",
                  static_cast<int>(jst.date.year()), static_cast<unsigned>(jst.date.month()),
                  static_cast<unsigned>(jst.date.day()), static_cast<long>(jst.time.hours().count()),
                  static_cast<long>(jst.time.minutes().count()), static_cast<long>(jst.time.seconds().count()));
    return buf;
}

std::string time_not_synced_message() { return "kyou-board time: not synced"; }

}  // namespace kyou
