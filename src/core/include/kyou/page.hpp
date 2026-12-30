#pragma once

#include <cstddef>

namespace kyou {

// 画面の並び(REQ-007)。0 番がふだんの画面。端まで行くと反対の端に回り、しばらく何もしないと 0 番に戻る
class PageRing {
public:
    // count: 画面の数(1 以上)、idle_ticks: 操作がないときに戻るまでの刻みの数
    PageRing(std::size_t count, int idle_ticks) : count_(count), idle_ticks_(idle_ticks) {}

    std::size_t current() const { return current_; }
    std::size_t count() const { return count_; }

    // 次(+)・前(−)の画面へ。変わったら true(画面が 1 つなら変わらない)
    bool next() { return go(current_ + 1); }
    bool previous() { return go(current_ + count_ - 1); }
    // ふだんの画面へ
    bool home() { return go(0); }
    // ボタンの操作があった。戻るまでの時間を数え直す
    void touch() { idle_ = 0; }
    // 1 刻み進める。0 番に戻ったら true
    bool tick();

private:
    bool go(std::size_t page);

    std::size_t count_;
    int idle_ticks_;
    std::size_t current_ = 0;
    int idle_ = 0;
};

}  // namespace kyou
