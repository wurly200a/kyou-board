#pragma once

namespace kyou {

// 定期的に届くはずのものが、長く届かないことを見つける(REQ-021。phase11c Step 2)。
// go-han の取得は、成功でも失敗でも結果が届く。どちらも届かなければ、取得のタスクが固まったとみなす
class Overdue {
public:
    explicit Overdue(int limit_ticks) : limit_ticks_(limit_ticks) {}

    void arrived() { ticks_ = 0; }
    // 1 刻み進める。expected = 今、届くはずか(機能が有効で、時刻が合っている)。届くはずでない間は数えない。
    // 届かないまま上限になったら true
    bool tick(bool expected) {
        ticks_ = expected ? ticks_ + 1 : 0;
        return ticks_ >= limit_ticks_;
    }

private:
    int limit_ticks_;
    int ticks_ = 0;
};

}  // namespace kyou
