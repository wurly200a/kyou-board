#include "kyou/garbage.hpp"

#include "kyou/app.hpp"
#include "kyou/saved_state.hpp"

namespace kyou::reminder {

Garbage::Garbage(const collection::ParseResult& rules, Storage* storage) : rules_(rules), storage_(storage) {
    if (!storage_) return;
    storage_log_ = "kyou-board storage: ";
    const auto text = storage_->read(kStateKey);
    if (!text) {
        storage_log_ += "nothing saved";
    } else if (const auto state = decode_state(*text)) {
        done_ = *state;
        storage_log_ += "restored done " + (done_.date ? iso_date(*done_.date) : "none");
    } else {
        storage_log_ += "unreadable, ignored";
    }
}

void Garbage::collect(std::optional<std::chrono::sys_seconds> now, std::vector<Notice>& out) const {
    if (auto n = make_notice(rules_, now, done_)) out.push_back(std::move(*n));
}

void Garbage::fill(Screen& screen, std::optional<std::chrono::sys_seconds> now) const { screen.garbage = view(now); }

EnterResult Garbage::enter(std::optional<std::chrono::sys_seconds> now) {
    auto result = on_enter(rules_, now, done_);
    if (result.changed && storage_ && !storage_->write(kStateKey, encode_state(done_)))
        result.log += "\nkyou-board storage: write failed";
    return result;
}

}  // namespace kyou::reminder
