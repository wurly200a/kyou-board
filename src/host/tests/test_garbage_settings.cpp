#include <gtest/gtest.h>

#include <map>
#include <string>

#include "kyou/clock.hpp"
#include "kyou/garbage.hpp"
#include "kyou/garbage_settings.hpp"
#include "kyou/reminder.hpp"

using namespace std::chrono;
using namespace kyou::reminder;
using kyou::collection::parse_schedule;

namespace {

sys_seconds jst(int y, unsigned m, unsigned d, int h, int min) {
    return sys_days{year{y} / m / d} + hours{h} + minutes{min} - kyou::kJstOffset;
}

struct MapStorage : kyou::Storage {
    std::map<std::string, std::string, std::less<>> values;
    std::optional<std::string> read(std::string_view key) override {
        const auto it = values.find(key);
        return it == values.end() ? std::nullopt : std::optional(it->second);
    }
    bool write(std::string_view key, std::string_view value) override {
        values[std::string(key)] = value;
        return true;
    }
};

// 架空の地域。可燃は火・金、資源は水
const std::string kYear = "period 2027-04-01 2028-03-31\nitem A 可燃\nitem B 資源\nA weekly tue fri\nB weekly wed\n";
const std::string kNextYear = "period 2028-04-01 2029-03-31\nitem X 可燃\nitem Y 古紙\nX weekly mon thu\nY nth 1 sat\n";
const auto kInitial = parse_schedule("item K 元の\nK weekly sun mon tue wed thu fri sat\n");

std::string notice(const Settings& s, sys_seconds t) {
    const auto n = make_notice(s, t);
    return n ? n->text : "";
}

}  // namespace

// 知らせる時刻の保存の形: 書いて読むと同じ
TEST(Req015_Hours, RoundTrip) {
    EXPECT_EQ(encode_hours({}), "v1 evening=20:00 morning=06:00-09:00");
    EXPECT_EQ(encode_hours({17 * 60 + 30, 270, 720, false, false}), "v1 evening=17:30 morning=04:30-12:00 evening-off morning-off");
    for (const Hours h : {Hours{}, Hours{17 * 60, 240, 270, false, true}, Hours{23 * 60 + 30, 690, 720, true, false}, Hours{1200, 360, 540, false, false}}) {
        EXPECT_TRUE(valid(h));
        EXPECT_EQ(decode_hours(encode_hours(h)), h);
    }
}

TEST(Req015_Hours, RefusesUnknownOrOutOfRange) {
    for (const char* bad : {"", "v2 evening=20:00 morning=06:00-09:00", "v1 evening=20:00", "v1 evening=20:00 morning=06:00",
                            "v1 evening=20:15 morning=06:00-09:00", "v1 evening=16:30 morning=06:00-09:00",
                            "v1 evening=24:00 morning=06:00-09:00", "v1 evening=20:00 morning=03:30-09:00",
                            "v1 evening=20:00 morning=06:00-12:30", "v1 evening=20:00 morning=09:00-09:00",
                            "v1 evening=20:00 morning=06:00-09:00 x", "v1 evening=2x:00 morning=06:00-09:00",
                            "v1 evening=20:60 morning=06:00-09:00"})
        EXPECT_FALSE(decode_hours(bad)) << bad;
}

// 変えた時刻で知らせ、「済み」の対象の日も同じ時刻で替わる
TEST(Req015_Hours, NoticesFollowTheHours) {
    Settings s(parse_schedule(kYear));
    s.hours = {18 * 60 + 30, 5 * 60, 7 * 60 + 30};
    // 2027-06-01 は火(可燃)、6/2 は水(資源)
    EXPECT_EQ(notice(s, jst(2027, 6, 1, 4, 59)), "");
    EXPECT_EQ(notice(s, jst(2027, 6, 1, 5, 0)), "今日 可燃");
    EXPECT_EQ(notice(s, jst(2027, 6, 1, 7, 29)), "今日 可燃");
    EXPECT_EQ(notice(s, jst(2027, 6, 1, 7, 30)), "");
    EXPECT_EQ(notice(s, jst(2027, 6, 1, 18, 29)), "");
    EXPECT_EQ(notice(s, jst(2027, 6, 1, 18, 30)), "明日 資源");
    DoneState done;
    EXPECT_FALSE(on_enter(s, jst(2027, 6, 1, 7, 30), done).changed);
    EXPECT_TRUE(on_enter(s, jst(2027, 6, 1, 18, 30), done).changed);
    EXPECT_EQ(done.date, year_month_day(2027y / 6 / 2));
}

// 片方だけを切れる。切っても「済み」にはできる
TEST(Req015_Hours, EachNoticeCanBeOff) {
    Settings s(parse_schedule(kYear));
    s.hours.evening = false;
    EXPECT_EQ(notice(s, jst(2027, 6, 1, 20, 0)), "");
    EXPECT_EQ(notice(s, jst(2027, 6, 2, 6, 0)), "今日 資源");
    DoneState done;
    EXPECT_TRUE(on_enter(s, jst(2027, 6, 1, 20, 0), done).changed);
    s.hours = {};
    s.hours.morning = false;
    EXPECT_EQ(notice(s, jst(2027, 6, 1, 20, 0)), "明日 資源");
    EXPECT_EQ(notice(s, jst(2027, 6, 2, 6, 0)), "");
}

TEST(Req015_Load, InitialTableWhenNothingIsSaved) {
    MapStorage storage;
    for (kyou::Storage* p : {static_cast<kyou::Storage*>(nullptr), static_cast<kyou::Storage*>(&storage)}) {
        const auto r = load_settings(p, kInitial);
        EXPECT_EQ(r.settings.state, Settings::State::Ready);
        EXPECT_EQ(r.settings.hours, Hours{});
        EXPECT_EQ(notice(r.settings, jst(2027, 6, 1, 20, 0)), "明日 元の");
        EXPECT_EQ(r.log.back(), "kyou-board rules: no table saved");
    }
}

// 出荷時の本体: 作った人の地域の表は入っていない(REQ-015)
TEST(Req015_Load, FactoryDeviceIsUnset) {
    MapStorage storage;
    const auto r = load_settings(&storage);
    EXPECT_EQ(r.settings.state, Settings::State::Unset);
    EXPECT_EQ(notice(r.settings, jst(2027, 6, 1, 20, 0)), "");
}

TEST(Req015_Load, SavedTablesAndHours) {
    MapStorage storage;
    storage.write(kTableKey, encode_table(kYear));
    storage.write(kNextTableKey, encode_table(kNextYear));
    storage.write(kHoursKey, "v1 evening=19:00 morning=06:00-09:00");
    const auto r = load_settings(&storage, kInitial);
    EXPECT_EQ(r.log, (std::vector<std::string>{"kyou-board rules: 2 items, 2 rules, 0 exceptions", "kyou-board rules: saved table",
                                               "kyou-board rules: next table saved", "kyou-board reminder: hours evening=19:00 morning=06:00-09:00"}));
    EXPECT_EQ(notice(r.settings, jst(2027, 6, 1, 19, 0)), "明日 資源");
    // 年度の境目: 3/31(金)の晩は、次の表の 4/1(第 1 土曜の古紙)を知らせる
    EXPECT_EQ(notice(r.settings, jst(2028, 3, 31, 19, 0)), "明日 古紙");
    const auto v = make_view(r.settings, jst(2028, 3, 30, 12, 0));
    EXPECT_EQ(v.tomorrow.items.at(0).name, "可燃");
    EXPECT_EQ(v.note, "次の古紙 4/1(土)");  // 次の表がまだ始まっていない日から見ても、次の表の品目
}

// 読めない表のとき、はじめの表で知らせない
TEST(Req015_Load, UnreadableTableIsAnError) {
    for (const std::string& bad : {"v2\n" + kYear, std::string("v1\nitem A 可燃\nA weekly tueday\n")}) {
        MapStorage storage;
        storage.write(kTableKey, bad);
        const auto r = load_settings(&storage, kInitial);
        EXPECT_EQ(r.settings.state, Settings::State::Error);
        EXPECT_EQ(notice(r.settings, jst(2027, 6, 1, 20, 0)), "");
        EXPECT_EQ(make_view(r.settings, jst(2027, 6, 1, 20, 0)).message, "ルールに誤り");
    }
}

// 次の表と時刻が読めなくても、今の表は使う
TEST(Req015_Load, BadNextTableOrHoursAreIgnored) {
    MapStorage storage;
    storage.write(kTableKey, encode_table(kYear));
    storage.write(kNextTableKey, encode_table("item A 可燃\nA weekly tue\n"));  // 期間がない
    storage.write(kHoursKey, "v1 evening=20:01 morning=06:00-09:00");
    const auto r = load_settings(&storage, kInitial);
    EXPECT_EQ(r.settings.hours, Hours{});
    EXPECT_EQ(notice(r.settings, jst(2027, 6, 1, 20, 0)), "明日 資源");
    EXPECT_EQ(r.log.size(), 4u);
}

// 設定する前: 案内を出し、知らせも「済み」もない
TEST(Req015_Unset, ShowsHowToStart) {
    const Settings s(parse_schedule(""));
    const auto v = make_view(s, jst(2027, 4, 1, 20, 0));
    EXPECT_FALSE(v.show_days);
    EXPECT_EQ(v.message + "|" + v.message_more + "|" + v.note, "ゴミの日が未設定|－か＋で「ブラウザ|で設定」を開く");
    EXPECT_EQ(notice(s, jst(2027, 4, 1, 20, 0)), "");
    DoneState done;
    EXPECT_FALSE(on_enter(s, jst(2027, 4, 1, 20, 0), done).changed);
}

// 終わりの 30 日前から次の表を促し、過ぎても同じ曜日で知らせる
TEST(Req015_Expiry, AsksForTheNextTableAndKeepsGoing) {
    const Settings s(parse_schedule(kYear));
    EXPECT_NE(make_view(s, jst(2028, 3, 1, 12, 0)).note, "4月からの分を設定");
    EXPECT_EQ(make_view(s, jst(2028, 3, 2, 12, 0)).note, "4月からの分を設定");
    EXPECT_EQ(make_view(s, jst(2028, 5, 1, 12, 0)).note, "4月からの分を設定");
    EXPECT_EQ(notice(s, jst(2028, 5, 1, 20, 0)), "明日 可燃");
    // 取り消せる間は、取り消し方を先に出す
    EXPECT_EQ(make_view(s, jst(2028, 5, 1, 20, 0), {year_month_day(2028y / 5 / 2)}).note, "右上で取り消し");
    const Settings mid(parse_schedule("period 2027-10-16 2028-10-15\nitem A 可燃\nA weekly tue\n"));
    EXPECT_EQ(make_view(mid, jst(2028, 10, 10, 12, 0)).note, "10/16からの分を設定");
}
