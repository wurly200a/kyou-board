// 知らせの共通の仕組み(REQ-009。phase11a Step 0 の決めること 3・4・6)。試験用の機能を足して、重なったときの動きを確かめる
#include <gtest/gtest.h>

#include <string>
#include <vector>

#include "kyou/app.hpp"
#include "kyou/clock.hpp"
#include "sample_area.hpp"

using namespace std::chrono;
using kyou::App;
using kyou::Band;
using kyou::ButtonAction;
using kyou::ButtonEvent;
using kyou::ButtonId;
using kyou::InputSource;
using kyou::make_band;
using kyou::Notice;
using kyou::NoticeKind;

namespace {

sys_seconds jst(int y, unsigned m, unsigned d, int h, int min) {
    return sys_days{year{y} / m / d} + hours{h} + minutes{min} - kyou::kJstOffset;
}

const kyou::collection::ParseResult& area() {
    static const auto r = kyou::collection::parse_schedule(kyou::host::sample_area_text());
    return r;
}

struct NullLed : kyou::Led {
    bool on = false;
    void set(bool v) override { on = v; }
};

// 決めた知らせを出し、確認すると消す
struct FakeFeature : kyou::Feature {
    std::vector<Notice> open;
    void collect(std::optional<sys_seconds>, std::vector<Notice>& out) const override {
        out.insert(out.end(), open.begin(), open.end());
    }
    kyou::EnterResult confirm(const Notice& n, std::optional<sys_seconds>) override {
        std::erase(open, n);
        return {true, "fake: confirmed " + n.text};
    }
    kyou::EnterResult enter(std::optional<sys_seconds>) override { return {false, "fake: enter"}; }
};

const ButtonEvent kEnter{ButtonAction::Press, InputSource::Uart, ButtonId::Enter};
const Notice kRain{NoticeKind::Rain, "明日 雨", "雨"};
const Notice kMeal{NoticeKind::Meal, "明日夕 父 家→なし", "明日夕 父"};

struct Fixture {
    NullLed led;
    FakeFeature fake;
    kyou::reminder::Garbage garbage{area()};
    App app{{&garbage, &fake}, led};
    std::optional<kyou::Screen> last;

    void settle(sys_seconds t) {
        for (int i = 0; i <= App::kEnterHoldTicks; i++)
            if (auto u = app.update(t); u.redraw) last = u.redraw;
    }
    std::string band() const { return last && last->band ? last->band->text + last->band->more : ""; }
};

}  // namespace

TEST(Req009_Band, ShowsTheFirstAndTheRest) {
    EXPECT_EQ(make_band({}), std::nullopt);
    EXPECT_EQ(make_band({kRain}), (Band{"明日 雨", ""}));
    EXPECT_EQ(make_band({kRain, kMeal, kMeal}), (Band{"明日 雨", "+2"}));
}

// 帯に入りきらないときだけ、短い文にする
TEST(Req009_Band, ShortensOnlyWhenItDoesNotFit) {
    EXPECT_EQ(kyou::text_width("明日 a・"), 24 + 6 + 6 + 12);
    const Notice three{NoticeKind::Garbage, "明日 可燃・資源・不燃", "明日 可燃ほか"};
    ASSERT_EQ(kyou::text_width(three.text), kyou::kBandWidth);
    EXPECT_EQ(make_band({three})->text, three.text);
    EXPECT_EQ(make_band({three, kMeal}), (Band{three.short_text, "+1"}));
    const Notice four{NoticeKind::Garbage, "明日 可燃・資源・不燃・枝木", "明日 可燃ほか"};
    EXPECT_EQ(make_band({four})->text, four.short_text);
}

// ゴミ出し → 雨 → 予定の変更の順に出て、Enter で 1 つずつ確認する。最後まで確認すると LED が止まる
TEST(Req009_App, ConfirmsOneByOneInOrder) {
    Fixture f;
    const auto t = jst(2026, 12, 16, 20, 0);
    f.fake.open = {kMeal, kRain};  // 起きた順と、出す順は違う
    f.settle(t);
    EXPECT_EQ(f.band(), "明日 資源・枝木+2");
    EXPECT_EQ(f.app.on_event(kEnter, t), "kyou-board reminder: done 2026-12-17");
    f.settle(t);
    EXPECT_EQ(f.band(), "明日 雨+1");
    EXPECT_EQ(f.app.on_event(kEnter, t), "fake: confirmed 明日 雨");
    f.settle(t);
    EXPECT_EQ(f.band(), "明日夕 父 家→なし");
    EXPECT_EQ(f.app.on_event(kEnter, t), "fake: confirmed 明日夕 父 家→なし");
    EXPECT_EQ(f.app.update(t, false).log, "kyou-board led: off");
    EXPECT_FALSE(f.led.on);
    f.settle(t);
    // 知らせがなくなってからの Enter は、画面の機能(ゴミ出し)に渡る
    EXPECT_EQ(f.app.on_event(kEnter, t), "kyou-board reminder: undo 2026-12-17");
}

// 続けて押しても、次の知らせを読む前に消さない
TEST(Req009_App, DoublePressConfirmsOnlyOne) {
    Fixture f;
    const auto t = jst(2026, 12, 16, 15, 0);
    f.fake.open = {kRain, kMeal};
    f.settle(t);
    EXPECT_EQ(f.app.on_event(kEnter, t), "fake: confirmed 明日 雨");
    f.app.update(t, false);
    EXPECT_EQ(f.app.on_event(kEnter, t), "kyou-board enter: ignored (too soon)");
    EXPECT_EQ(f.fake.open, std::vector<Notice>{kMeal});
}

// まだ画面に出していない知らせは確認しない。後から来た優先の低い知らせは、今の知らせの確認を妨げない
TEST(Req009_App, ConfirmsOnlyWhatIsShown) {
    Fixture f;
    const auto t = jst(2026, 12, 16, 15, 0);
    f.fake.open = {kMeal};
    f.settle(t);
    f.fake.open.push_back(kRain);  // update より先に Enter が来た
    EXPECT_EQ(f.app.on_event(kEnter, t), "kyou-board enter: ignored (too soon)");
    f.settle(t);
    EXPECT_EQ(f.band(), "明日 雨+1");

    f.fake.open = {kRain};
    f.settle(t);
    f.fake.open.push_back(kMeal);
    f.app.update(t);
    EXPECT_EQ(f.app.on_event(kEnter, t), "fake: confirmed 明日 雨");
}

// 時間帯が終わって消えた知らせの後ろに、残りの知らせがそのまま出る
TEST(Req009_App, TheRestStaysWhenTheFirstExpires) {
    Fixture f;
    f.fake.open = {kMeal};
    f.settle(jst(2026, 12, 17, 8, 59));
    EXPECT_EQ(f.band(), "今日 資源・枝木+1");
    f.settle(jst(2026, 12, 17, 9, 0));
    EXPECT_EQ(f.band(), "明日夕 父 家→なし");
}
