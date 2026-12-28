#include "kyou/app.hpp"

#include <algorithm>
#include <utility>

namespace kyou {

std::string screen_message(bool on) { return on ? "kyou-board screen: on" : "kyou-board screen: off"; }

std::string led_message(bool blink) { return blink ? "kyou-board led: blink" : "kyou-board led: off"; }

App::App(reminder::Garbage& garbage, Led& led, std::vector<Feature*> others, Home home)
    : garbage_(garbage), features_(std::move(others)), pages_(features_.size() + 1, kPageReturnTicks), led_(led) {
    features_.insert(home == Home::Others ? features_.end() : features_.begin(), &garbage_);
}

std::vector<App::Pending> App::pending(std::optional<std::chrono::sys_seconds> now) const {
    std::vector<Pending> all;
    for (Feature* f : features_) {
        std::vector<Notice> notices;
        f->collect(now, notices);
        for (auto& n : notices) all.push_back({f, std::move(n)});
    }
    std::stable_sort(all.begin(), all.end(),
                     [](const Pending& a, const Pending& b) { return a.notice.kind < b.notice.kind; });
    return all;
}

std::string App::page_message() const {
    return "kyou-board page: " + std::to_string(pages_.current() + 1) + "/" + std::to_string(pages_.count());
}

std::string App::on_event(const ButtonEvent& event, std::optional<std::chrono::sys_seconds> now) {
    if (event.action != ButtonAction::Press) return "";
    pages_.touch();
    idle_ticks_ = 0;
    if (!screen_on_) {
        screen_on_ = true;
        enter_hold_ = kEnterHoldTicks;  // 続けて 2 回押して、読む前に確認しない(ADR-0032 と同じ)
        return screen_message(true);
    }
    if (event.id == ButtonId::Minus) return pages_.previous() ? page_message() : "";
    if (event.id == ButtonId::Plus) return pages_.next() ? page_message() : "";
    if (enter_hold_ > 0) return "kyou-board enter: ignored (too soon)";
    const auto all = pending(now);
    // 画面に出したものと違う知らせ(出たばかり)は、次の update で見せるまで確認しない
    if (!all.empty() && front_ != all.front().notice) return "kyou-board enter: ignored (too soon)";
    const auto result = all.empty() ? features_[pages_.current()]->enter(now) : all.front().owner->confirm(all.front().notice, now);
    if (result.changed) enter_hold_ = kEnterHoldTicks;
    return result.log;
}

App::Update App::update(std::optional<std::chrono::sys_seconds> now, bool advance) {
    Update u;
    if (advance && enter_hold_ > 0) enter_hold_--;
    auto add_log = [&](const std::string& line) {
        if (!line.empty()) u.log += (u.log.empty() ? "" : "\n") + line;
    };
    if (advance && pages_.tick()) add_log(page_message());
    if (advance && screen_on_ && ++idle_ticks_ >= kScreenOffTicks) {
        screen_on_ = false;
        add_log(screen_message(false));
    }
    if (screen_on_ != screen_told_) {
        screen_told_ = screen_on_;
        u.screen_on = screen_on_;
    }
    for (Feature* f : features_) add_log(f->tick(now));

    std::vector<Notice> notices;
    for (auto& p : pending(now)) notices.push_back(std::move(p.notice));
    const auto front = notices.empty() ? std::nullopt : std::optional(notices.front());
    if (front != front_) {
        front_ = front;
        enter_hold_ = kEnterHoldTicks;
    }

    Screen screen{garbage_.view(now), make_band(notices), pages_.current()};
    features_[pages_.current()]->fill(screen, now);
    if (shown_ != screen) {
        shown_ = screen;
        u.redraw = std::move(screen);
    }

    if (const bool blink = std::any_of(notices.begin(), notices.end(), [](const Notice& n) { return !n.quiet; }); blink != blink_) {
        blink_ = blink;
        add_log(led_message(blink_));
        ticks_ = 0;
        lit_ = blink_;  // 点滅は点灯から始める
        led_.set(lit_);
    } else if (blink_ && advance && ++ticks_ % kBlinkTicks == 0) {
        lit_ = !lit_;
        led_.set(lit_);
    }
    return u;
}

}  // namespace kyou
