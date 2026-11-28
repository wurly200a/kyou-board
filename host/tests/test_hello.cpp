#include <gtest/gtest.h>

#include "kyou/hello.hpp"

// REQ-101: ホストで実行できる(起動ログの形)
TEST(Req101_HelloMessage, ContainsTargetAndVersion) {
    EXPECT_EQ(kyou::hello_message("host", "0.1.0"), "kyou-board hello target=host version=0.1.0");
}

// REQ-102: 同じロジックが ESP32(QEMU・実機)でも同じ形のログを出す
TEST(Req102_HelloMessage, SameFormatForEsp32) {
    EXPECT_EQ(kyou::hello_message("esp32", "0.1.0"), "kyou-board hello target=esp32 version=0.1.0");
}
