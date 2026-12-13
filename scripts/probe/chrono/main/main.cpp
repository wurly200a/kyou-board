// QEMU / ホストで同じ出力を出す。2026-12-14〜2027-01-10 の毎日と、第 n 曜日のいくつか
#include <cstdio>

#include "calendar.hpp"

static void run() {
    std::printf("probe: %s\n", probe::info().c_str());
    for (unsigned d = 14; d <= 31; ++d) std::printf("probe: %s\n", probe::describe(2026, 12, d).c_str());
    for (unsigned d = 1; d <= 10; ++d) std::printf("probe: %s\n", probe::describe(2027, 1, d).c_str());
    std::printf("probe: 2026-12 2nd Thu = %u\n", probe::nth_weekday(2026, 12, 4, 2));
    std::printf("probe: 2027-02 4th Wed = %u\n", probe::nth_weekday(2027, 2, 3, 4));
    std::printf("probe: 2028-02 5th Tue = %u\n", probe::nth_weekday(2028, 2, 2, 5));
    std::printf("probe: done\n");
}

#ifdef ESP_PLATFORM
extern "C" void app_main(void) { run(); }
#else
int main() { run(); }
#endif
