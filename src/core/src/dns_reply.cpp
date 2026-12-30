#include "kyou/dns_reply.hpp"

namespace kyou {

std::vector<std::uint8_t> dns_reply(std::span<const std::uint8_t> q, std::array<std::uint8_t, 4> address) {
    constexpr std::size_t kHeader = 12;
    // 返事(QR)や、ふつうの問い合わせでないもの(OPCODE)は相手にしない。質問は 1 つだけ(実際に使われる形)
    if (q.size() < kHeader || (q[2] & 0xf8) != 0 || q[4] != 0 || q[5] != 1) return {};
    std::size_t end = kHeader;
    while (true) {  // 名前: 長さと中身のくり返し。長さ 0 で終わる
        if (end >= q.size() || q[end] > 63) return {};
        const std::size_t length = q[end];
        end += 1 + length;
        if (length == 0) break;
    }
    if (end + 4 > q.size()) return {};
    const bool wants_address = q[end] == 0 && q[end + 1] == 1 && q[end + 2] == 0 && q[end + 3] == 1;  // 型 A、クラス IN
    end += 4;

    std::vector<std::uint8_t> out(q.begin(), q.begin() + end);  // 後ろの付加情報(EDNS)は捨てる
    out[2] = 0x84 | (q[2] & 1);  // 返事、権威あり。RD は写す
    out[3] = 0x80;               // RA、エラーなし
    for (std::size_t i = 6; i < kHeader; i++) out[i] = 0;
    if (wants_address) {
        out[7] = 1;
        // 名前は質問のものを指す(0xc00c)、A、IN、TTL 0(覚えさせない。ふだんの Wi-Fi に戻ったときに困らないように)、4 バイト
        for (const std::uint8_t b : {0xc0, 0x0c, 0, 1, 0, 1, 0, 0, 0, 0, 0, 4}) out.push_back(b);
        out.insert(out.end(), address.begin(), address.end());
    }
    return out;
}

}  // namespace kyou
