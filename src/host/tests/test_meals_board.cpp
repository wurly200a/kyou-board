// go-han の画面の中身と変更の知らせ(REQ-010、REQ-011。kyou::meals::Board と kyou::App)。名前と予定は架空
#include <gtest/gtest.h>

#include <map>

#include "display_memory.hpp"
#include "kyou/app.hpp"
#include "kyou/clock.hpp"
#include "kyou/meals_board.hpp"
#include "kyou/rules_data.hpp"
#include "kyou/ui/ui.hpp"

using namespace std::chrono;
using namespace kyou::meals;
using kyou::App;
using kyou::ButtonAction;
using kyou::ButtonId;
using kyou::InputSource;

namespace {

constexpr Meal X = Meal::None, H = Meal::Home, B = Meal::Bento;
constexpr year_month_day k28{year{2026}, month{12}, day{28}};

sys_seconds jst(unsigned d, int h, int m = 0, int s = 0) {
    return sys_days{year{2026} / 12 / d} + hours{h} + minutes{m} + seconds{s} - kyou::kJstOffset;
}

struct MemoryStorage : kyou::Storage {
    std::map<std::string, std::string, std::less<>> data;
    int writes = 0;
    bool fail = false;
    std::optional<std::string> read(std::string_view key) override {
        const auto it = data.find(key);
        return it == data.end() ? std::nullopt : std::optional(it->second);
    }
    bool write(std::string_view key, std::string_view value) override {
        writes++;
        if (fail) return false;
        data[std::string(key)] = value;
        return true;
    }
};

struct NullLed : kyou::Led {
    bool on = false;
    void set(bool v) override { on = v; }
};

// 12/28(月)から 3 日。火・水の朝昼はゴミ出しの知らせがない
Plan plan() { return {k28, {{1, "ちち", {{{B, H}, {B, H}, {H, H}}}}, {2, "たろう", {{{B, H}, {B, H}, {X, X}}}}}}; }

struct Fixture {
    MemoryStorage storage;
    NullLed led;
    kyou::collection::ParseResult rules = kyou::collection::parse_schedule(kyou::default_rules_text());
    kyou::reminder::Garbage garbage{rules};
    Board board{&storage};
    App app{garbage, led, {&board}, App::Home::Others};  // 製品と同じ: go-han がふだんの画面
    std::optional<kyou::Screen> last;
    std::string log;

    void got(Plan p, sys_seconds t) { board.receive({Fetched::Status::Ok, std::move(p)}, t); }
    void run(sys_seconds t, int ticks = App::kEnterHoldTicks + 1) {
        for (int i = 0; i < ticks; i++) {
            auto u = app.update(t);
            if (u.redraw) last = u.redraw;
            if (!u.log.empty()) log += u.log + "\n";
        }
    }
    std::string press(ButtonId id, sys_seconds t) {
        const auto r = app.on_event({ButtonAction::Press, InputSource::Uart, id}, t);
        run(t);
        return r;
    }
    std::string band() const { return last && last->band ? last->band->text + "|" + last->band->more : ""; }
};

}  // namespace

TEST(Req010_Board, ViewShowsInitialsAndDates) {
    Fixture f;
    f.got(plan(), jst(28, 12));
    f.run(jst(28, 12));
    ASSERT_TRUE(f.last->meals);  // ふだんの画面
    const auto& v = *f.last->meals;
    EXPECT_EQ(v.lines[0], "");
    EXPECT_EQ(v.days, (std::array<std::string, 3>{"28月", "29火", "30水"}));
    ASSERT_EQ(v.columns.size(), 2u);
    EXPECT_EQ(v.columns[0].name, "ち");
    EXPECT_EQ(v.columns[1].name, "た");
    EXPECT_EQ(v.columns[1].days[2], (DayMeals{X, X}));
    EXPECT_FALSE(f.last->band);  // 初めての取得は知らせない
}

// REQ-008: ふだんの画面は go-han。ゴミ出しに切り替えても、30 秒で戻る
TEST(Req008_App, MealsAreTheHomePage) {
    Fixture f;
    const auto t = jst(28, 12);
    f.got(plan(), t);
    f.run(t);
    EXPECT_EQ(f.press(ButtonId::Plus, t), "kyou-board page: 2/2");
    EXPECT_FALSE(f.last->meals);
    f.run(t, App::kPageReturnTicks);
    EXPECT_TRUE(f.last->meals);
    EXPECT_NE(f.log.find("kyou-board page: 1/2"), std::string::npos);
}

// ゴミ出しの知らせは go-han の画面にも出て、Enter で「済み」になる。知らせがなければ、Enter は「済み」に触らない
TEST(Req008_App, GarbageIsConfirmedFromTheMealsPage) {
    Fixture f;
    const auto t = jst(17, 20);  // 明日 12/18 は可燃
    f.run(t);
    ASSERT_TRUE(f.last->meals && f.last->band);
    EXPECT_EQ(f.press(ButtonId::Enter, t), "kyou-board reminder: done 2026-12-18");
    EXPECT_FALSE(f.last->band);
    EXPECT_EQ(f.press(ButtonId::Enter, t), "kyou-board meals: nothing to confirm");
    EXPECT_TRUE(f.garbage.done().date);
    f.press(ButtonId::Plus, t);  // 取り消しは、ゴミ出しの画面で
    EXPECT_EQ(f.press(ButtonId::Enter, t), "kyou-board reminder: undo 2026-12-18");
}

TEST(Req010_Board, SaysWhyThereIsNoTable) {
    Board b;
    EXPECT_EQ(b.view(std::nullopt).lines, (std::array<std::string, 2>{"時刻を合わせています", "Wi-Fi を確かめて"}));
    b.tick(jst(28, 12));
    EXPECT_EQ(b.view(jst(28, 12, 59)).lines[0], "取得しています");
    EXPECT_EQ(b.view(jst(28, 13)).lines, (std::array<std::string, 2>{"取得できません", ""}));
    b.receive({Fetched::Status::Denied, {}}, jst(28, 12));
    EXPECT_EQ(b.view(jst(28, 12)).lines, (std::array<std::string, 2>{"取得できません", "トークンを確かめて"}));
    b.receive({Fetched::Status::Ok, plan()}, jst(28, 15));
    b.receive({Fetched::Status::Failed, {}}, jst(28, 15, 5));
    EXPECT_EQ(b.view(jst(28, 15, 59)).lines[0], "");  // 1 時間は、前に取れた予定を出す
    EXPECT_EQ(b.view(jst(28, 16)).lines, (std::array<std::string, 2>{"取得できません", "最後の取得 15:00"}));
    EXPECT_EQ(b.view(jst(29, 0)).lines[1], "最後の取得 28日15:00");
    b.receive({Fetched::Status::Ok, Plan{k28, {}}}, jst(28, 17));
    EXPECT_EQ(b.view(jst(28, 17)).lines[0], "予定がありません");
}

TEST(Req010_Board, MoreThanFourPeopleTakeTurns) {
    Board b;
    Plan p{k28, {}};
    for (int i = 1; i <= 6; i++) p.people.push_back({i, std::string(1, static_cast<char>('A' + i - 1)), {}});
    b.receive({Fetched::Status::Ok, p}, jst(28, 12));
    std::string seen;
    for (int s = 0; s < 2 * kGroupSeconds; s += kGroupSeconds)
        for (const auto& c : b.view(jst(28, 12, 0, s)).columns) seen += c.name;
    std::sort(seen.begin(), seen.end());
    EXPECT_EQ(seen, "ABCDEF");
}

// REQ-010: 接続先がなければ機能を足さないので、画面は 1 つのまま
TEST(Req010_Board, OffMeansOnePage) {
    Fixture f;
    App app(f.garbage, f.led, {}, App::Home::Others);
    app.update(jst(28, 12));
    EXPECT_EQ(app.on_event({ButtonAction::Press, InputSource::Uart, ButtonId::Plus}, jst(28, 12)), "");
}

TEST(Req011_Board, ChangeIsNotifiedOnceAndSaved) {
    Fixture f;
    const auto t = jst(28, 12);
    f.got(plan(), t);
    f.run(t);
    auto changed = plan();
    changed.people[1].days[1].dinner = X;
    f.got(changed, t);
    f.run(t);
    EXPECT_EQ(f.band(), "明日夕 た " + meal_mark(H) + "→" + meal_mark(X) + "|");
    EXPECT_TRUE(f.log.find("kyou-board meals: 1 unconfirmed") != std::string::npos);
    EXPECT_TRUE(f.log.find("led: blink") != std::string::npos);
    EXPECT_TRUE(f.last->meals->columns[1].changed[1][1]);
    EXPECT_FALSE(f.last->meals->columns[0].changed[1][1]);
    EXPECT_EQ(f.press(ButtonId::Enter, t), "kyou-board meals: confirmed 1");
    EXPECT_EQ(f.band(), "");
    EXPECT_FALSE(f.last->meals->columns[1].changed[1][1]);
    f.got(changed, t);  // 同じ変更は二度知らせない
    f.run(t);
    EXPECT_EQ(f.band(), "");
    const int writes = f.storage.writes;
    f.run(t, 100);
    EXPECT_EQ(f.storage.writes, writes);  // 変わらなければ書かない

    Board again(&f.storage);  // 再起動
    EXPECT_EQ(again.storage_log(), "kyou-board meals: restored");
    again.receive({Fetched::Status::Ok, changed}, t);
    EXPECT_EQ(again.tick(t), "");
    again.receive({Fetched::Status::Ok, plan()}, t);  // 止まっている間の変更は知らせる
    EXPECT_EQ(again.tick(t), "kyou-board meals: 1 unconfirmed");
}

TEST(Req011_Board, TwoOneByOneThreeAtOnce) {
    Fixture f;
    const auto t = jst(28, 12);
    f.got(plan(), t);
    f.run(t);
    auto changed = plan();
    changed.people[1].days[1].dinner = X;
    changed.people[0].days[0].dinner = X;
    f.got(changed, t);
    f.run(t);
    EXPECT_EQ(f.band(), "今日夕 ち " + meal_mark(H) + "→" + meal_mark(X) + "|+1");  // 近い食事から
    f.press(ButtonId::Enter, t);
    EXPECT_EQ(f.band(), "明日夕 た " + meal_mark(H) + "→" + meal_mark(X) + "|");
    changed.people[0].days[1] = {X, X};
    f.got(changed, t);
    f.run(t);
    EXPECT_EQ(f.band(), "食事の変更 3件|");
    EXPECT_EQ(f.press(ButtonId::Enter, t), "kyou-board meals: confirmed 3");
    EXPECT_EQ(f.band(), "");
}

// 件数が同じでも中身が変わったら、見せてから 1 秒は確認を受けない
TEST(Req011_Board, DoesNotConfirmWhatWasNotShown) {
    Fixture f;
    const auto t = jst(28, 12);
    f.got(plan(), t);
    f.run(t);
    auto changed = plan();
    changed.people[0].days[1] = {X, X};
    changed.people[1].days[1].dinner = X;
    f.got(changed, t);
    f.run(t);
    changed.people[1].days[1] = {X, H};
    f.got(changed, t);
    f.app.update(t);
    EXPECT_EQ(f.app.on_event({ButtonAction::Press, InputSource::Uart, ButtonId::Enter}, t), "kyou-board enter: ignored (too soon)");
}

// 22:00〜6:00 は帯だけで、LED は点滅しない
TEST(Req011_Board, QuietAtNight) {
    Fixture f;
    f.got(plan(), jst(28, 22));
    f.run(jst(28, 22));
    f.log.clear();
    auto changed = plan();
    changed.people[1].days[1].dinner = X;
    f.got(changed, jst(29, 3));
    f.run(jst(29, 3));
    EXPECT_NE(f.band(), "");
    EXPECT_FALSE(f.led.on);
    EXPECT_EQ(f.log.find("led: blink"), std::string::npos);
    f.run(jst(29, 10));
    EXPECT_NE(f.log.find("led: blink"), std::string::npos);
}

TEST(Req011_Board, WriteFailureIsLogged) {
    Fixture f;
    f.storage.fail = true;
    f.got(plan(), jst(28, 12));
    f.run(jst(28, 12));
    EXPECT_NE(f.log.find("kyou-board storage: write failed"), std::string::npos);
}

// 帯が出ている間も 3 日とも見える(3 日目が帯の上に収まる)。変更のます目は反転する
TEST(Req011_Screen, TableFitsAboveTheBand) {
    Board b;
    b.receive({Fetched::Status::Ok, plan()}, jst(28, 12));
    b.tick(jst(28, 12));
    auto changed = plan();
    changed.people[1].days[1].dinner = X;
    b.receive({Fetched::Status::Ok, changed}, jst(28, 12));
    b.tick(jst(28, 12));
    std::vector<kyou::Notice> n;
    b.collect(jst(28, 12), n);
    kyou::Screen s;
    b.fill(s, jst(28, 12));
    s.band = kyou::make_band(n);
    kyou::host::MemoryDisplay mem;
    kyou::ui::Ui ui(mem);
    ui.show(s);
    ui.refresh();
    int third = 0;
    for (int y = 36; y < 48; y++)
        for (int x = 26; x < 50; x++) third += mem.last.lit(x, y);
    EXPECT_GT(third, 60);  // 3 日目の家が 2 つ
    EXPECT_TRUE(mem.last.lit(26 + 26 + 12 - 1, 24));  // 2 人目・2 日目・夕の地
    EXPECT_FALSE(mem.last.lit(26 + 12 - 1, 24));      // 1 人目は反転しない
    EXPECT_TRUE(mem.last.lit(0, 48));
}
