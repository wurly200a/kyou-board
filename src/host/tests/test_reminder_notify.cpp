// 通知と「済み」のロジック(REQ-002、REQ-003。phase08b Step 0 の決めること 1・2)
#include <gtest/gtest.h>

#include "kyou/clock.hpp"
#include "kyou/collection.hpp"
#include "kyou/reminder.hpp"
#include "kyou/rules_data.hpp"

using namespace std::chrono;
using kyou::reminder::Button;
using kyou::reminder::DoneState;
using kyou::reminder::LedMode;
using kyou::reminder::make_view;
using kyou::reminder::Notify;
using kyou::reminder::on_button;

namespace {

sys_seconds jst(int y, unsigned m, unsigned d, int h, int min, int s = 0) {
    return sys_days{year{y} / m / d} + hours{h} + minutes{min} + seconds{s} - kyou::kJstOffset;
}

// wurly200a の地域: 12/15(火)可燃、12/16(水)なし、12/17(木)資源・枝木、12/18(金)可燃
const kyou::collection::ParseResult& area() {
    static const auto r = kyou::collection::parse_schedule(kyou::default_rules_text());
    return r;
}

Notify notify_at(sys_seconds t, const DoneState& done = {}) { return make_view(area(), t, done).notify; }

}  // namespace

// REQ-002: 前の晩。sim-test の固定の時刻(phase08b Step 0 の決めること 5)
TEST(Req002_Notify, EveningBeforeCollection) {
    const auto v = make_view(area(), jst(2026, 12, 16, 20, 0), {});
    EXPECT_EQ(v.notify, Notify::Evening);
    EXPECT_EQ(v.led, LedMode::Blink);
    EXPECT_EQ(v.note, "明日 資源・枝木");
    EXPECT_FALSE(v.tomorrow.done);
    EXPECT_EQ(v.header, "12/16(水) 20:00");  // 表示の部分は 08a のまま
}

// REQ-002: 当日の朝
TEST(Req002_Notify, MorningOfCollection) {
    const auto v = make_view(area(), jst(2026, 12, 17, 6, 30), {});
    EXPECT_EQ(v.notify, Notify::Morning);
    EXPECT_EQ(v.led, LedMode::Blink);
    EXPECT_EQ(v.note, "ボタンで「済み」");
}

// 境目は始まりを含み、終わりを含まない
TEST(Req002_Notify, Boundaries) {
    EXPECT_EQ(notify_at(jst(2026, 12, 16, 19, 59, 59)), Notify::None);
    EXPECT_EQ(notify_at(jst(2026, 12, 16, 20, 0, 0)), Notify::Evening);
    EXPECT_EQ(notify_at(jst(2026, 12, 16, 23, 59, 59)), Notify::Evening);
    EXPECT_EQ(notify_at(jst(2026, 12, 17, 0, 0, 0)), Notify::None);
    EXPECT_EQ(notify_at(jst(2026, 12, 17, 5, 59, 59)), Notify::None);
    EXPECT_EQ(notify_at(jst(2026, 12, 17, 6, 0, 0)), Notify::Morning);
    EXPECT_EQ(notify_at(jst(2026, 12, 17, 8, 59, 59)), Notify::Morning);
    EXPECT_EQ(notify_at(jst(2026, 12, 17, 9, 0, 0)), Notify::None);
    // 知らせのない時刻は、4 行目も LED も 08a のまま
    const auto v = make_view(area(), jst(2026, 12, 16, 15, 0), {});
    EXPECT_EQ(v, make_view(area(), jst(2026, 12, 16, 15, 0)));
    EXPECT_EQ(v.led, LedMode::Off);
}

// 対象の日に品目がなければ知らせない(12/16 は品目なし)
TEST(Req002_Notify, NothingWithoutItems) {
    EXPECT_EQ(notify_at(jst(2026, 12, 15, 21, 0)), Notify::None);
    EXPECT_EQ(notify_at(jst(2026, 12, 16, 7, 0)), Notify::None);
    EXPECT_EQ(make_view(area(), jst(2026, 12, 15, 21, 0), {}).note, "次の資源 12/17(木)");
}

TEST(Req002_Notify, NothingWhenUnsyncedOrRulesError) {
    const auto v = make_view(area(), std::nullopt, {});
    EXPECT_EQ(v.notify, Notify::None);
    EXPECT_EQ(v.led, LedMode::Off);
    EXPECT_EQ(v.note, "Wi-Fi を確かめて");
    const auto bad = kyou::collection::parse_schedule("item K 可燃ごみ\nK weekly tueday\n");
    EXPECT_EQ(make_view(bad, jst(2026, 12, 14, 20, 0), {}).notify, Notify::None);
}

// 08a の表示だけの形(各ターゲットが Step 3 まで使う)は知らせない
TEST(Req002_Notify, DisplayOnlyFormHasNoNotification) {
    const auto v = make_view(area(), jst(2026, 12, 16, 20, 0));
    EXPECT_EQ(v.notify, Notify::None);
    EXPECT_EQ(v.led, LedMode::Off);
    EXPECT_EQ(v.note, "次の可燃 12/18(金)");
}

// REQ-003: 前の晩に「済み」にすると、その晩の知らせが止まり、翌朝も知らせない(「済み」は収集日に付ける)
TEST(Req003_Done, EveningDoneCoversNextMorning) {
    DoneState done;
    const auto r = on_button(area(), jst(2026, 12, 16, 20, 30), Button::Done, done);
    EXPECT_TRUE(r.changed);
    EXPECT_EQ(r.log, "kyou-board reminder: done 2026-12-17");
    EXPECT_EQ(done.date, year_month_day{year{2026} / 12 / 17});

    const auto evening = make_view(area(), jst(2026, 12, 16, 20, 31), done);
    EXPECT_EQ(evening.notify, Notify::None);
    EXPECT_EQ(evening.led, LedMode::Off);
    EXPECT_TRUE(evening.tomorrow.done);
    EXPECT_FALSE(evening.today.done);
    EXPECT_EQ(evening.note, "済み 取り消しは左");

    const auto morning = make_view(area(), jst(2026, 12, 17, 6, 30), done);
    EXPECT_EQ(morning.notify, Notify::None);
    EXPECT_TRUE(morning.today.done);
    EXPECT_EQ(morning.note, "済み 取り消しは左");

    // 取り消せない時刻になっても「済」は残り、4 行目は次の収集に戻る
    const auto noon = make_view(area(), jst(2026, 12, 17, 9, 0), done);
    EXPECT_TRUE(noon.today.done);
    EXPECT_EQ(noon.note, "次の不燃 12/24(木)");

    // 日が過ぎたら見ない
    const auto next = make_view(area(), jst(2026, 12, 18, 7, 0), done);
    EXPECT_FALSE(next.today.done);
    EXPECT_FALSE(next.tomorrow.done);
    EXPECT_EQ(next.notify, Notify::Morning);  // 12/18 の可燃
}

// REQ-003: 朝(0:00〜9:00)は当日を「済み」にする
TEST(Req003_Done, MorningDoneTargetsToday) {
    DoneState done;
    EXPECT_TRUE(on_button(area(), jst(2026, 12, 17, 0, 0), Button::Done, done).changed);
    EXPECT_EQ(done.date, year_month_day{year{2026} / 12 / 17});
    done = {};
    EXPECT_TRUE(on_button(area(), jst(2026, 12, 17, 8, 59, 59), Button::Done, done).changed);
    EXPECT_EQ(make_view(area(), jst(2026, 12, 17, 8, 59, 59), done).notify, Notify::None);
}

// REQ-003: 取り消すと知らせが戻る。取り消すものがなければ何もしない
TEST(Req003_Done, UndoBringsNotificationBack) {
    DoneState done;
    on_button(area(), jst(2026, 12, 16, 20, 30), Button::Done, done);
    const auto r = on_button(area(), jst(2026, 12, 16, 20, 40), Button::Undo, done);
    EXPECT_TRUE(r.changed);
    EXPECT_EQ(r.log, "kyou-board reminder: undo 2026-12-17");
    EXPECT_EQ(done, DoneState{});
    EXPECT_EQ(make_view(area(), jst(2026, 12, 16, 20, 40), done).notify, Notify::Evening);

    const auto again = on_button(area(), jst(2026, 12, 16, 20, 41), Button::Undo, done);
    EXPECT_FALSE(again.changed);
    EXPECT_EQ(again.log, "kyou-board reminder: nothing to undo on 2026-12-17");
}

// REQ-003: 2 回押しても 1 回と同じ(チャタリングが残っても二重にならない)
TEST(Req003_Done, PressingTwiceIsTheSame) {
    DoneState done;
    on_button(area(), jst(2026, 12, 16, 20, 30), Button::Done, done);
    const DoneState once = done;
    const auto r = on_button(area(), jst(2026, 12, 16, 20, 30), Button::Done, done);
    EXPECT_FALSE(r.changed);
    EXPECT_EQ(r.log, "kyou-board reminder: already done 2026-12-17");
    EXPECT_EQ(done, once);
}

// 時間帯の外・品目のない日・未同期・ルールの誤りでは何もしない(ログだけ)
TEST(Req003_Done, IgnoredWhenNoTarget) {
    DoneState done;
    auto r = on_button(area(), jst(2026, 12, 17, 9, 0), Button::Done, done);
    EXPECT_FALSE(r.changed);
    EXPECT_EQ(r.log, "kyou-board reminder: done ignored (outside the hours)");
    r = on_button(area(), jst(2026, 12, 16, 19, 59, 59), Button::Undo, done);
    EXPECT_EQ(r.log, "kyou-board reminder: undo ignored (outside the hours)");
    r = on_button(area(), jst(2026, 12, 15, 21, 0), Button::Done, done);
    EXPECT_EQ(r.log, "kyou-board reminder: done ignored (no collection on 2026-12-16)");
    r = on_button(area(), std::nullopt, Button::Done, done);
    EXPECT_EQ(r.log, "kyou-board reminder: done ignored (time not synced)");
    const auto bad = kyou::collection::parse_schedule("item K 可燃ごみ\nK weekly tueday\n");
    r = on_button(bad, jst(2026, 12, 16, 20, 30), Button::Done, done);
    EXPECT_EQ(r.log, "kyou-board reminder: done ignored (rules have errors)");
    EXPECT_EQ(done, DoneState{});
}

// 前の晩の知らせの品目名は「・」でつなぐ(3 品目以上も全部。画面は 1 行に収まらない分を切る)
TEST(Req002_Notify, EveningNamesAllItems) {
    const auto r = kyou::collection::parse_schedule(
        "item K 可燃ごみ short=可燃\nitem S 資源ごみ short=資源\nitem F 不燃ごみ short=不燃\n"
        "K weekly mon\nS weekly mon\nF weekly mon\n");
    EXPECT_EQ(make_view(r, jst(2026, 12, 13, 21, 0), {}).note, "明日 可燃・資源・不燃");  // 12/13 は日曜
}
