#include "kyou/app.hpp"

#include <algorithm>
#include <utility>

namespace kyou {

std::string screen_message(bool on) { return on ? "kyou-board screen: on" : "kyou-board screen: off"; }

std::string led_message(bool blink) { return blink ? "kyou-board led: blink" : "kyou-board led: off"; }

App::App(std::vector<Feature*> features, Led& led, Feature* info)
    : features_(std::move(features)), pages_(features_.size() + (info ? 1 : 0), kPageReturnTicks), led_(led) {
    if (info) features_.push_back(info);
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
    if (reset_enabled_ && hold_.on_event(event) == ResetHold::Change::Cancelled) {
        pages_.home();
        return "kyou-board wifi: erase cancelled";
    }
    if (event.action != ButtonAction::Press) return "";
    pages_.touch();
    idle_ticks_ = 0;
    if (!screen_on_) {
        screen_on_ = true;
        enter_hold_ = kEnterHoldTicks;  // 続けて 2 回押して、読む前に確認しない(ADR-0032 と同じ)
        return screen_message(true);
    }
    // 2 つ目を押しても画面を替えない。長押しの画面が出ている間は、Enter も受けない
    if (reset_enabled_ && (hold_.both() || hold_.shown())) return "";
    if (event.id == ButtonId::Minus) return pages_.previous() ? page_message() : "";
    if (event.id == ButtonId::Plus) return pages_.next() ? page_message() : "";
    if (!features_[pages_.current()]->shows_band()) return features_[pages_.current()]->enter(now).log;  // 見えない知らせは確認しない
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
    if (advance && reset_enabled_) {
        if (hold_.both()) {
            pages_.touch();
            idle_ticks_ = 0;
        }
        if (hold_.tick() == ResetHold::Change::Shown) add_log("kyou-board wifi: erasing after a longer hold");
        if (hold_.done() && !reset_told_) u.reset = reset_told_ = true;
    }
    // 情報の画面は、パスワードを読みながら入れる間に戻らないように、消灯のときに戻す(phase12b Step 5)
    if (advance && features_[pages_.current()]->shows_band() && pages_.tick()) add_log(page_message());
    if (advance && screen_on_ && ++idle_ticks_ >= kScreenOffTicks) {
        screen_on_ = false;
        if (pages_.home()) add_log(page_message());
        add_log(screen_message(false));
    }
    if (screen_on_ != screen_told_) {
        screen_told_ = screen_on_;
        u.screen_on = screen_on_;
    }
    if (pages_.current() != page_told_) {
        features_[page_told_]->leave();
        page_told_ = pages_.current();
    }
    for (Feature* f : features_) add_log(f->tick(now));

    std::vector<Notice> notices;
    for (auto& p : pending(now)) notices.push_back(std::move(p.notice));
    const auto front = notices.empty() ? std::nullopt : std::optional(notices.front());
    if (front != front_) {
        front_ = front;
        enter_hold_ = kEnterHoldTicks;
    }

    // 帯を重ねない画面から戻ったところでは、帯を見る前に確認しないように、少し待つ
    const bool band_shown = features_[pages_.current()]->shows_band();
    if (band_shown && !band_shown_) enter_hold_ = kEnterHoldTicks;
    band_shown_ = band_shown;

    Screen screen{{}, band_shown ? make_band(notices) : std::nullopt, pages_.current()};
    features_[pages_.current()]->fill(screen, now);
    if (hold_.shown()) screen.reset_seconds = hold_.seconds_left();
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
