// 初期設定の間の名前の問い合わせ(REQ-012。phase12a Step 4)
#include <gtest/gtest.h>

#include "kyou/dns_reply.hpp"

using kyou::dns_reply;
using Bytes = std::vector<std::uint8_t>;

namespace {

constexpr std::array<std::uint8_t, 4> kIp = {192, 168, 4, 1};

Bytes query(std::uint8_t type) {
    return {0x12, 0x34, 0x01, 0x00, 0, 1, 0, 0, 0, 0, 0, 0, 7, 'e', 'x', 'a', 'm', 'p', 'l', 'e', 4, 't', 'e', 's', 't', 0, 0, type, 0, 1};
}

}  // namespace

TEST(Req012_Dns, AnyNameGetsTheDeviceAddress) {
    auto want = query(1);
    want[2] = 0x85;
    want[3] = 0x80;
    want[7] = 1;
    for (const std::uint8_t b : {0xc0, 0x0c, 0, 1, 0, 1, 0, 0, 0, 0, 0, 4, 192, 168, 4, 1}) want.push_back(b);
    EXPECT_EQ(dns_reply(query(1), kIp), want);
    // 付加情報(EDNS)が付いていても同じ返事
    auto edns = query(1);
    edns[11] = 1;
    for (const std::uint8_t b : {0, 0, 41, 4, 0xd0, 0, 0, 0, 0, 0, 0}) edns.push_back(b);
    EXPECT_EQ(dns_reply(edns, kIp), want);
}

TEST(Req012_Dns, OtherTypesGetAnEmptyAnswer) {
    for (const std::uint8_t type : {28, 65}) {  // AAAA、HTTPS
        const auto r = dns_reply(query(type), kIp);
        ASSERT_EQ(r.size(), query(type).size());
        EXPECT_EQ(r[3] & 0x0f, 0);
        EXPECT_EQ(r[7], 0);
    }
}

TEST(Req012_Dns, BrokenOrUnexpectedPacketsAreIgnored) {
    const auto good = query(1);
    for (std::size_t n = 0; n < good.size(); n++) EXPECT_TRUE(dns_reply({good.data(), n}, kIp).empty()) << n;
    auto reply = good, two = good, pointer = good, overrun = good;
    reply[2] |= 0x80;
    two[5] = 2;
    pointer[12] = 0xc0;
    overrun[12] = 63;
    for (const auto& bad : {reply, two, pointer, overrun}) EXPECT_TRUE(dns_reply(bad, kIp).empty());
}
