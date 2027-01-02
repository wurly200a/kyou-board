#pragma once

#include <array>
#include <optional>
#include <string>
#include <vector>

#include "kyou/notice.hpp"
#include "kyou/storage.hpp"
#include "kyou/weather.hpp"

// 天気の画面と雨の知らせ(REQ-017、REQ-021。phase14 Step 0 の決めること 6〜8)
namespace kyou::weather {

// GET する場所: "/bosai/forecast/data/forecast/130000.json"
std::string request_path(const Area& area);

// 画面の中身。lines[0] が空でなければ、予報の代わりにこの 3 行を出す
struct View {
    struct Row {
        std::string day;  // "今日"、"明日"
        Outlook outlook;
        std::string temps;   // "18/12"、" 3/-2"。分からないところは "--"
        std::string chance;  // その日でいちばん高い降水確率: "60%"。分からなければ "--"
        bool operator==(const Row&) const = default;
    };
    std::array<std::string, 3> lines;
    std::string area;      // "東京地方"
    std::string reported;  // "5時発表"。入りきらなければ短くする
    std::array<Row, 2> rows;
    std::string slots;  // 今日の 6 時間ごとの降水確率: "雨 -- 10 60 50%"。過ぎた枠は "--"
    bool operator==(const View&) const = default;
};

class Board : public Feature {
public:
    // area がなければ「地域が未設定」。storage があれば、確認した日を復元し、確認したときに書く
    explicit Board(std::optional<Area> area = std::nullopt, const RainRule& rule = {}, Storage* storage = nullptr);

    // 取得の結果を渡す。取れなかったときは nullopt。前の予報は、古くなるまで使う
    void receive(std::optional<Forecast> forecast);

    View view(std::optional<std::chrono::sys_seconds> now) const;

    void collect(std::optional<std::chrono::sys_seconds> now, std::vector<Notice>& out) const override;
    EnterResult confirm(const Notice& notice, std::optional<std::chrono::sys_seconds> now) override;
    EnterResult enter(std::optional<std::chrono::sys_seconds>) override { return {}; }
    void fill(Screen& screen, std::optional<std::chrono::sys_seconds> now) const override;

private:
    std::optional<Rain> rain(std::optional<std::chrono::sys_seconds> now) const;

    std::optional<Area> area_;
    RainRule rule_;
    Storage* storage_;
    std::optional<Date> confirmed_;
    std::optional<Forecast> forecast_;  // 最後に取れたもの
    bool asked_ = false;                // 一度でも結果が届いた
};

}  // namespace kyou::weather
