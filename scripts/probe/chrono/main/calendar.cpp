#include "calendar.hpp"

#include <chrono>
#include <cstdio>

namespace probe {
using namespace std::chrono;

namespace {
// wurly200a の地域のルール(docs/prompts/phase06.md の前提): 火・金 K、木 S + F/E 隔週、2026-12-17 が E
constexpr year_month_day kAnchorE{year{2026}, December, day{17}};
}

std::string describe(int y, unsigned m, unsigned d) {
    const year_month_day ymd{year{y}, month{m}, day{d}};
    const sys_days sd{ymd};
    const weekday wd{sd};
    std::string items;
    if (wd == Tuesday || wd == Friday) items += " K";
    if (wd == Thursday) {
        items += " S";
        const auto weeks = (sd - sys_days{kAnchorE}).count() / 7;  // 木曜どうしなので 7 で割り切れる
        items += (weeks % 2 == 0) ? " E" : " F";
    }
    static const char* names[] = {"Sun", "Mon", "Tue", "Wed", "Thu", "Fri", "Sat"};
    char buf[32];
    std::snprintf(buf, sizeof buf, "%04d-%02u-%02u %s", y, m, d, names[wd.c_encoding()]);
    return std::string(buf) + (items.empty() ? " -" : items);
}

unsigned nth_weekday(int y, unsigned m, unsigned wd, unsigned n) {
    const year_month_weekday ymw{year{y}, month{m}, weekday{wd}[n]};
    return static_cast<unsigned>(year_month_day{sys_days{ymw}}.day());
}

std::string info() {
    char buf[96];
    std::snprintf(buf, sizeof buf, "__cplusplus=%ld __cpp_lib_chrono=%ld GCC=%d.%d.%d", (long)__cplusplus,
#ifdef __cpp_lib_chrono
                  (long)__cpp_lib_chrono,
#else
                  0L,
#endif
                  __GNUC__, __GNUC_MINOR__, __GNUC_PATCHLEVEL__);
    return buf;
}
}  // namespace probe
