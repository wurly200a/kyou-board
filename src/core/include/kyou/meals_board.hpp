#pragma once

#include <array>
#include <optional>
#include <string>
#include <vector>

#include "kyou/meals.hpp"
#include "kyou/notice.hpp"
#include "kyou/storage.hpp"

// go-han の画面と変更の知らせ(REQ-010、REQ-011。phase11b Step 0 の決めること 1〜7)
namespace kyou::meals {

// GET する場所。接続先の後ろに付ける: "/api/meals?date=2026-12-27&days=3"
std::string request_path(std::chrono::year_month_day today);

// 取得の結果
struct Fetched {
    enum class Status { Ok, Failed, Denied };  // Denied = トークンが違う(401・403)
    Status status = Status::Failed;
    std::optional<Plan> plan;  // Ok のときだけ
};

// 知らせの文の中で、表と同じ絵を出す字(私用領域)。描く側(kyou::ui)が絵に置き換える
inline constexpr char32_t kMealMark = 0xE000;  // + Meal の値
std::string meal_mark(Meal meal);

inline constexpr std::size_t kColumns = 4;  // 一度に見せる人数
inline constexpr int kGroupSeconds = 5;     // 5 人以上のときに、次の 4 人へ替わる間隔

// 画面の中身。lines[0] が空でなければ、表の代わりにこの 2 行を出す
struct View {
    struct Column {
        std::string name;  // 先頭の 1 文字
        std::array<DayMeals, kDays> days;
        std::array<std::array<bool, 2>, kDays> changed{};  // [日][昼・夕]。確認していない変更(反転する)
        bool operator==(const Column&) const = default;
    };
    std::array<std::string, 2> lines;
    std::array<std::string, kDays> days;  // "27日"、"28月"、" 1火"
    std::vector<Column> columns;
    bool operator==(const View&) const = default;
};

class Board : public Feature {
public:
    // storage があれば、確認した予定を復元し、変わったときだけ書く。nullptr なら保存しない
    explicit Board(Storage* storage = nullptr);

    // 復元の結果のログの行。storage がなければ空
    const std::string& storage_log() const { return storage_log_; }

    // 取得の結果を渡す。知らせと画面に出るのは、次の tick から
    void receive(Fetched fetched, std::chrono::sys_seconds now);

    View view(std::optional<std::chrono::sys_seconds> now) const;

    std::string tick(std::optional<std::chrono::sys_seconds> now) override;
    void collect(std::optional<std::chrono::sys_seconds> now, std::vector<Notice>& out) const override;
    EnterResult confirm(const Notice& notice, std::optional<std::chrono::sys_seconds> now) override;
    EnterResult enter(std::optional<std::chrono::sys_seconds> now) override;
    void fill(Screen& screen, std::optional<std::chrono::sys_seconds> now) const override;

private:
    std::string save(const Confirmed& confirmed);  // 変わっていれば覚えて書く。書けなければログの行

    Storage* storage_;
    std::string storage_log_;
    std::optional<Confirmed> confirmed_;
    std::optional<Plan> plan_;    // 最後に取れたもの
    std::vector<Change> changes_;  // 確認していない変更(tick が作る)
    unsigned revision_ = 0;        // changes_ が変わるたびに増やす
    std::optional<std::chrono::sys_seconds> last_ok_;
    std::optional<std::chrono::sys_seconds> since_;  // 時刻が合って、取得を待ち始めたとき
    bool denied_ = false;
};

}  // namespace kyou::meals
