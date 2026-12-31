#pragma once

#include <string>

#include "kyou/collection.hpp"
#include "kyou/notice.hpp"
#include "kyou/reminder.hpp"
#include "kyou/storage.hpp"

namespace kyou::reminder {

// ゴミ出しの機能: 「済み」の状態を持ち、画面の中身と知らせを出す。中身のロジックは kyou/reminder.hpp
class Garbage : public Feature {
public:
    // storage があれば「済み」を復元し、変わったときだけ書く(REQ-006)。nullptr なら保存しない(再起動で消える)
    explicit Garbage(const collection::ParseResult& rules, Storage* storage = nullptr);

    // 復元の結果のログの行("kyou-board storage: restored done 2026-12-17" など)。storage がなければ空
    const std::string& storage_log() const { return storage_log_; }

    View view(std::optional<std::chrono::sys_seconds> now) const { return make_view(rules_, now, done_); }
    void collect(std::optional<std::chrono::sys_seconds> now, std::vector<Notice>& out) const override;
    // どちらも「済み」と取り消しの切り替え(知らせが出ているのは済みでないときなので、確認は「済み」になる)。
    // 保存に失敗したら、ログは 2 行
    EnterResult confirm(const Notice&, std::optional<std::chrono::sys_seconds> now) override { return enter(now); }
    EnterResult enter(std::optional<std::chrono::sys_seconds> now) override;

    void fill(Screen& screen, std::optional<std::chrono::sys_seconds> now) const override;

    const DoneState& done() const { return done_; }

private:
    const collection::ParseResult& rules_;
    Storage* storage_;
    std::string storage_log_;
    DoneState done_;
};

}  // namespace kyou::reminder
