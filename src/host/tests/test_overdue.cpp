// 届くはずの結果が届かないこと(REQ-021。phase11c Step 2)
#include <gtest/gtest.h>

#include "kyou/overdue.hpp"

using kyou::Overdue;

TEST(Req021_Overdue, FiresAtTheLimit) {
    Overdue w(3);
    EXPECT_FALSE(w.tick(true));
    EXPECT_FALSE(w.tick(true));
    EXPECT_TRUE(w.tick(true));
}

TEST(Req021_Overdue, ArrivalRestartsTheCount) {
    Overdue w(3);
    w.tick(true);
    w.tick(true);
    w.arrived();
    EXPECT_FALSE(w.tick(true));
    EXPECT_FALSE(w.tick(true));
    EXPECT_TRUE(w.tick(true));
}

// go-han が無効のとき・時刻が合う前は数えない
TEST(Req021_Overdue, DoesNotCountWhileNothingIsExpected) {
    Overdue w(3);
    for (int i = 0; i < 100; i++) EXPECT_FALSE(w.tick(false));
    EXPECT_FALSE(w.tick(true));
    EXPECT_FALSE(w.tick(true));
    EXPECT_FALSE(w.tick(false));
    EXPECT_FALSE(w.tick(true));
}
