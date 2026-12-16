// 「済み」の保存と復元(REQ-006。phase09 Step 0 の決めること 3・4)
#include <gtest/gtest.h>

#include <filesystem>
#include <map>

#include "kyou/app.hpp"
#include "kyou/clock.hpp"
#include "kyou/rules_data.hpp"
#include "kyou/saved_state.hpp"
#include "storage_file.hpp"

using namespace std::chrono;
using kyou::ButtonAction;
using kyou::ButtonEvent;
using kyou::ButtonId;
using kyou::InputSource;
using kyou::reminder::App;
using kyou::reminder::decode_state;
using kyou::reminder::DoneState;
using kyou::reminder::encode_state;
using kyou::reminder::LedMode;

namespace {

const kyou::collection::ParseResult& area() {
    static const auto r = kyou::collection::parse_schedule(kyou::default_rules_text());
    return r;
}

struct FakeLed : kyou::Led {
    void set(bool) override {}
};

struct MemoryStorage : kyou::Storage {
    std::map<std::string, std::string, std::less<>> values;
    int writes = 0;
    bool fail = false;
    std::optional<std::string> read(std::string_view key) override {
        const auto it = values.find(key);
        return it == values.end() ? std::nullopt : std::optional(it->second);
    }
    bool write(std::string_view key, std::string_view value) override {
        writes++;
        if (fail) return false;
        values[std::string(key)] = value;
        return true;
    }
};

const ButtonEvent kDone{ButtonAction::Press, InputSource::Uart, ButtonId::First};
const ButtonEvent kUndo{ButtonAction::Press, InputSource::Uart, ButtonId::Second};
const DoneState kThu{year{2026} / 12 / 17};
// 2026-12-16(水)20:00 JST。翌日の 12/17(木)に品目がある
const sys_seconds kEvening = sys_days{year{2026} / 12 / 16} + hours{20} - kyou::kJstOffset;

}  // namespace

TEST(Req006_State, EncodeAndDecode) {
    EXPECT_EQ(encode_state(kThu), "v1 done=2026-12-17");
    EXPECT_EQ(encode_state({}), "v1 done=");
    EXPECT_EQ(decode_state("v1 done=2026-12-17"), kThu);
    EXPECT_EQ(decode_state("v1 done="), DoneState{});
}

TEST(Req006_State, RejectsUnknownOrBroken) {
    for (const char* s : {"", "v1", "v2 done=2026-12-17", "v1 done=2026-12-1", "v1 done=2026-12-177", "v1 done=2026/12/17",
                          "v1 done=2026-1a-17", "v1 done=2026-02-30", "v1 done=2026-13-01", "v1 done=-026-12-17", "\xff\xff"})
        EXPECT_FALSE(decode_state(s)) << s;
}

// 再起動 = 同じ保存先で App を作り直す
TEST(Req006_App, DoneAndUndoSurviveRestart) {
    MemoryStorage storage;
    FakeLed led;
    {
        App app(area(), led, &storage);
        EXPECT_EQ(app.storage_log(), "kyou-board storage: nothing saved");
        EXPECT_EQ(app.on_event(kDone, kEvening), "kyou-board reminder: done 2026-12-17");
    }
    {
        App app(area(), led, &storage);
        EXPECT_EQ(app.storage_log(), "kyou-board storage: restored done 2026-12-17");
        const auto u = app.update(kEvening);
        ASSERT_TRUE(u.redraw);
        EXPECT_TRUE(u.redraw->tomorrow.done);
        EXPECT_EQ(u.redraw->led, LedMode::Off);
        EXPECT_EQ(app.on_event(kUndo, kEvening), "kyou-board reminder: undo 2026-12-17");
    }
    App app(area(), led, &storage);
    EXPECT_EQ(app.storage_log(), "kyou-board storage: restored done none");
    EXPECT_EQ(app.update(kEvening).log, "kyou-board led: blink");
}

// 過ぎた日の「済み」が戻っても、次の収集日の知らせは止まらない
TEST(Req006_App, OldDoneDoesNotStopTheNextOne) {
    MemoryStorage storage;
    storage.values["state"] = "v1 done=2026-12-11";
    FakeLed led;
    App app(area(), led, &storage);
    EXPECT_EQ(app.update(kEvening).log, "kyou-board led: blink");
}

TEST(Req006_App, WritesOnlyWhenChanged) {
    MemoryStorage storage;
    FakeLed led;
    App app(area(), led, &storage);
    app.update(kEvening);
    app.on_event(kUndo, kEvening);                // nothing to undo
    app.on_event(kDone, kEvening - hours{5});     // 15:00 は時間帯の外
    app.on_event({ButtonAction::Release, InputSource::Uart, ButtonId::First}, kEvening);
    EXPECT_EQ(storage.writes, 0);
    app.on_event(kDone, kEvening);
    app.on_event(kDone, kEvening);  // already done
    EXPECT_EQ(storage.writes, 1);
    EXPECT_EQ(storage.values["state"], "v1 done=2026-12-17");
}

// 読めない値は「済み」なしとして動き(知らせる側に倒れる)、次の変更で上書きする
TEST(Req006_App, UnreadableIsIgnoredAndOverwritten) {
    MemoryStorage storage;
    storage.values["state"] = "v9 something new";
    FakeLed led;
    App app(area(), led, &storage);
    EXPECT_EQ(app.storage_log(), "kyou-board storage: unreadable, ignored");
    EXPECT_EQ(app.done(), DoneState{});
    EXPECT_EQ(storage.writes, 0);
    app.on_event(kDone, kEvening);
    EXPECT_EQ(storage.values["state"], "v1 done=2026-12-17");
}

TEST(Req006_App, WriteFailureKeepsDoneInMemory) {
    MemoryStorage storage;
    storage.fail = true;
    FakeLed led;
    App app(area(), led, &storage);
    EXPECT_EQ(app.on_event(kDone, kEvening), "kyou-board reminder: done 2026-12-17\nkyou-board storage: write failed");
    EXPECT_EQ(app.done(), kThu);
}

TEST(Req006_App, WorksWithoutStorage) {
    FakeLed led;
    App app(area(), led);
    EXPECT_EQ(app.storage_log(), "");
    EXPECT_EQ(app.on_event(kDone, kEvening), "kyou-board reminder: done 2026-12-17");
}

// ホストの保存先(ファイル)。作り直しても読め、書けない場所では失敗を返す
TEST(Req006_FileStorage, ReadsBackAndReportsFailure) {
    const auto dir = std::filesystem::path(testing::TempDir()) / "kyou-file-storage";
    std::filesystem::remove_all(dir);
    EXPECT_FALSE(kyou::host::FileStorage(dir).read("state"));
    EXPECT_TRUE(kyou::host::FileStorage(dir).write("state", "v1 done=2026-12-17"));
    EXPECT_TRUE(kyou::host::FileStorage(dir).write("state", "v1 done="));
    EXPECT_EQ(kyou::host::FileStorage(dir).read("state"), "v1 done=");
    EXPECT_FALSE(kyou::host::FileStorage(dir / "state").write("x", "y"));  // ファイルの下には作れない
    std::filesystem::remove_all(dir);
}
