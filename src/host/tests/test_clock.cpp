#include <gtest/gtest.h>

#include <chrono>

#include "clock_system.hpp"
#include "kyou/clock.hpp"

using namespace std::chrono;

namespace {

sys_seconds utc(int y, unsigned m, unsigned d, int h, int min, int s) {
    return sys_days{year{y} / m / d} + hours{h} + minutes{min} + seconds{s};
}

// テスト用の偽の時計(未同期も表せる)
class FakeClock : public kyou::Clock {
public:
    std::optional<sys_seconds> value;
    std::optional<sys_seconds> now() const override { return value; }
};

}  // namespace

// REQ-005: タイムゾーンは JST(UTC + 9 時間。日付が変わる境目)
TEST(Req005_Jst, AddsNineHours) {
    const auto jst = kyou::to_jst(utc(2026, 12, 13, 11, 21, 40));
    EXPECT_EQ(jst.date, year{2026} / December / 13);
    EXPECT_EQ(jst.time.hours(), hours{20});
    EXPECT_EQ(jst.time.minutes(), minutes{21});
    EXPECT_EQ(jst.time.seconds(), seconds{40});
}

TEST(Req005_Jst, DateChangesAtFifteenUtc) {
    EXPECT_EQ(kyou::to_jst(utc(2026, 12, 16, 14, 59, 59)).date, year{2026} / December / 16);
    const auto midnight = kyou::to_jst(utc(2026, 12, 16, 15, 0, 0));
    EXPECT_EQ(midnight.date, year{2026} / December / 17);
    EXPECT_EQ(midnight.time.to_duration(), seconds{0});
    // 年をまたぐ
    EXPECT_EQ(kyou::to_jst(utc(2026, 12, 31, 15, 0, 0)).date, year{2027} / January / 1);
}

TEST(Req005_TimeMessage, Format) {
    EXPECT_EQ(kyou::time_synced_message(utc(2026, 12, 13, 11, 21, 40)), "kyou-board time: synced 2026-12-13 20:21:40 JST");
    EXPECT_EQ(kyou::time_synced_message(utc(2027, 1, 4, 15, 5, 9)), "kyou-board time: synced 2027-01-05 00:05:09 JST");
    EXPECT_EQ(kyou::time_not_synced_message(), "kyou-board time: not synced");
}

// 時刻の HAL: 未同期は nullopt。テストでは偽の時計に差し替えられる
TEST(Req005_Clock, FakeClockCanBeUnsynced) {
    FakeClock c;
    const kyou::Clock& clock = c;
    EXPECT_EQ(clock.now(), std::nullopt);
    c.value = utc(2026, 12, 13, 0, 0, 0);
    EXPECT_EQ(clock.now(), utc(2026, 12, 13, 0, 0, 0));
}

TEST(Req005_Clock, HostSystemClockIsSynced) {
    const kyou::host::SystemClock clock;
    const auto now = clock.now();
    ASSERT_TRUE(now.has_value());
    const auto diff = floor<seconds>(system_clock::now()) - *now;
    EXPECT_LE(abs(diff), seconds{2});
}
