#include <gtest/gtest.h>

#include "display_memory.hpp"
#include "kyou/clock.hpp"
#include "kyou/collection.hpp"
#include "kyou/reminder.hpp"
#include "sample_area.hpp"
#include "kyou/ui/font.hpp"
#include "kyou/ui/ui.hpp"

using kyou::host::MemoryDisplay;
using kyou::ui::kHeight;
using kyou::ui::kWidth;
using kyou::ui::Ui;

namespace {
kyou::ui::Frame render_placeholder(std::string_view version, int* presents = nullptr) {
    MemoryDisplay mem;
    Ui ui(mem);
    ui.show_placeholder(version);
    ui.refresh();
    if (presents) *presents = mem.presents;
    return mem.last;
}
}  // namespace

// REQ-111: 画面のスナップショットの元になる 1bit のフレームが、LVGL から HAL に渡る
TEST(Req111_Framebuffer, PlaceholderReachesTheSink) {
    int presents = 0;
    const auto f = render_placeholder("0.1.0", &presents);
    EXPECT_EQ(presents, 1);
    // 1px の枠が四隅と辺に点灯している
    EXPECT_TRUE(f.lit(0, 0));
    EXPECT_TRUE(f.lit(kWidth - 1, 0));
    EXPECT_TRUE(f.lit(0, kHeight - 1));
    EXPECT_TRUE(f.lit(kWidth - 1, kHeight - 1));
    EXPECT_TRUE(f.lit(kWidth / 2, 0));
    // 文字のない右下の内側は消灯
    EXPECT_FALSE(f.lit(kWidth - 10, kHeight - 10));
    // 枠(128*2 + 62*2 = 380 px)より多く、画面の半分より少ない
    EXPECT_GT(f.lit_count(), 380);
    EXPECT_LT(f.lit_count(), kWidth * kHeight / 2);
}

// REQ-111: 同じ入力からは同じフレーム(スナップショットが決定的)
TEST(Req111_Framebuffer, SameInputSameFrame) {
    EXPECT_EQ(render_placeholder("0.1.0").bits, render_placeholder("0.1.0").bits);
}

// 版が変われば画面も変わる(内容が描かれていることの確認)
TEST(Req111_Framebuffer, VersionIsDrawn) {
    EXPECT_NE(render_placeholder("0.1.0").bits, render_placeholder("0.2.0").bits);
}

// 実機の OLED(SSD1315)へ送るページ形式: 8 行で 1 ページ、1 バイトが縦 8 画素(LSB が上)
TEST(Req111_Framebuffer, Ssd1306Pages) {
    kyou::ui::Frame f;
    auto set = [&](int x, int y) { f.bits[y * kyou::ui::kStride + x / 8] |= 0x80 >> (x % 8); };
    set(0, 0);
    set(0, 7);
    set(5, 9);
    set(127, 63);
    uint8_t pages[kWidth * kHeight / 8] = {};
    kyou::ui::to_ssd1306_pages(f, pages);
    EXPECT_EQ(pages[0], 0x81);                       // (0,0) と (0,7)
    EXPECT_EQ(pages[1 * kWidth + 5], 0x02);          // (5,9): ページ 1 の bit 1
    EXPECT_EQ(pages[7 * kWidth + 127], 0x80);        // (127,63): ページ 7 の bit 7
    int lit = 0;
    for (uint8_t b : pages) lit += __builtin_popcount(b);
    EXPECT_EQ(lit, 4);
}

namespace {

std::chrono::sys_seconds jst_at(int y, unsigned m, unsigned d, int h, int min) {
    using namespace std::chrono;
    return sys_days{year{y} / m / d} + hours{h} + minutes{min} - kyou::kJstOffset;
}

kyou::ui::Frame render(const kyou::Screen& s) {
    MemoryDisplay mem;
    Ui ui(mem);
    ui.show(s);
    ui.refresh();
    return mem.last;
}

kyou::ui::Frame render(const kyou::reminder::View& v) { return render(kyou::Screen{v, std::nullopt}); }

// ゴミ出しの画面と、その時刻の知らせの帯
kyou::Screen screen_at(const kyou::collection::ParseResult& rules, std::chrono::sys_seconds t) {
    const auto n = kyou::reminder::make_notice(rules, t);
    return {kyou::reminder::make_view(rules, t), n ? kyou::make_band({*n}) : std::nullopt};
}

// UTF-8 の文字列の字が、すべてフォントにあるか(ない字を返す)
std::string missing_glyphs(const std::string& s) {
    std::string missing;
    for (std::size_t i = 0; i < s.size();) {
        const auto c = static_cast<unsigned char>(s[i]);
        const int n = c < 0x80 ? 1 : c < 0xE0 ? 2 : c < 0xF0 ? 3 : 4;
        uint32_t cp = n == 1 ? c : c & (0xFF >> (n + 1));
        for (int k = 1; k < n; k++) cp = (cp << 6) | (static_cast<unsigned char>(s[i + k]) & 0x3F);
        lv_font_glyph_dsc_t dsc{};
        if (!lv_font_get_glyph_dsc(&kyou_font_12, &dsc, cp, 0)) missing += s.substr(i, n);
        i += n;
    }
    return missing;
}

}  // namespace

// REQ-001: リマインダーの画面が描かれ、中身が変われば画面も変わる
TEST(Req001_Screen, DrawsTheView) {
    const auto rules = kyou::collection::parse_schedule(kyou::host::sample_area_text());
    const auto a = render(kyou::reminder::make_view(rules, jst_at(2026, 12, 16, 15, 0)));
    const auto b = render(kyou::reminder::make_view(rules, jst_at(2026, 12, 17, 15, 0)));
    const auto c = render(kyou::reminder::make_view(rules, std::nullopt));
    EXPECT_GT(a.lit_count(), 300);
    EXPECT_NE(a.bits, b.bits);
    EXPECT_NE(a.bits, c.bits);
    EXPECT_EQ(a.bits, render(kyou::reminder::make_view(rules, jst_at(2026, 12, 16, 15, 0))).bits);  // 決定的
    // 横線(y = 14)は端から端まで点灯
    for (int x = 0; x < kWidth; x++) EXPECT_TRUE(a.lit(x, 14)) << x;
}

// REQ-002・REQ-009: 前の晩も当日の朝も、知らせは 4 行目の反転の帯(上端と下端の行は端から端まで点灯)
TEST(Req002_Screen, NotificationBand) {
    const auto rules = kyou::collection::parse_schedule(kyou::host::sample_area_text());
    const auto evening = render(screen_at(rules, jst_at(2026, 12, 16, 20, 0)));
    const auto morning = render(screen_at(rules, jst_at(2026, 12, 17, 6, 30)));
    const auto plain = render(screen_at(rules, jst_at(2026, 12, 16, 15, 0)));
    for (int x = 0; x < kWidth; x++) {
        for (const auto* f : {&evening, &morning}) {
            EXPECT_TRUE(f->lit(x, 48)) << x;
            EXPECT_TRUE(f->lit(x, kHeight - 1)) << x;
            EXPECT_FALSE(f->lit(x, 15)) << x;
        }
    }
    EXPECT_FALSE(plain.lit(0, 48));
}

// REQ-009: 残りの件数は帯の右端に出て、文を動かさない
TEST(Req009_Screen, MoreAtTheRightEnd) {
    const auto rules = kyou::collection::parse_schedule(kyou::host::sample_area_text());
    auto s = screen_at(rules, jst_at(2026, 12, 16, 20, 0));
    const auto one = render(s);
    s.band->more = "+1";
    const auto two = render(s);
    int changed_left = 0, dark_right = 0;
    for (int y = 48; y < kHeight; y++)
        for (int x = 0; x < kWidth; x++) {
            if (x < kWidth - 12) changed_left += one.lit(x, y) != two.lit(x, y);
            else dark_right += !two.lit(x, y);
        }
    EXPECT_EQ(changed_left, 0);
    EXPECT_GT(dark_right, 5);
}

// REQ-003: 「済み」にした日の行の右端に「済」
TEST(Req003_Screen, DoneMarkAtTheRightEnd) {
    const auto rules = kyou::collection::parse_schedule(kyou::host::sample_area_text());
    const kyou::reminder::DoneState done{std::chrono::year_month_day{std::chrono::year{2026} / 12 / 17}};
    const auto before = render(kyou::reminder::make_view(rules, jst_at(2026, 12, 16, 20, 0), {}));
    const auto after = render(kyou::reminder::make_view(rules, jst_at(2026, 12, 16, 20, 0), done));
    auto lit_in = [](const auto& f, int x0, int y0, int x1, int y1) {
        int n = 0;
        for (int y = y0; y < y1; y++)
            for (int x = x0; x < x1; x++) n += f.lit(x, y);
        return n;
    };
    EXPECT_EQ(lit_in(before, kWidth - 12, 31, kWidth, 45), 0);  // 「明日」の行の右端
    EXPECT_GT(lit_in(after, kWidth - 12, 31, kWidth, 45), 10);
    EXPECT_EQ(lit_in(after, kWidth - 12, 16, kWidth, 30), 0);  // 「今日」の行には出ない
}

// REQ-001: 画面に出す文字列(ロジックが作る文と、画面の側の「今日」「明日」「なし」)の字が、すべてフォントにある
TEST(Req001_Screen, EveryShownCharIsInTheFont) {
    const auto rules = kyou::collection::parse_schedule(kyou::host::sample_area_text());
    const auto bad = kyou::collection::parse_schedule("K weekly mon\n");
    std::vector<kyou::reminder::View> views = {kyou::reminder::make_view(rules, std::nullopt),
                                               kyou::reminder::make_view(bad, jst_at(2026, 12, 16, 15, 0))};
    // 1 週間の毎日(すべての曜日・品目が出る)
    for (unsigned d = 14; d <= 20; d++) views.push_back(kyou::reminder::make_view(rules, jst_at(2026, 12, d, 15, 0)));
    // 知らせと「済み」(phase08b): 1 週間の毎日の前の晩と当日の朝、それぞれ「済み」の前と後
    for (unsigned d = 14; d <= 20; d++) {
        const kyou::reminder::DoneState done{std::chrono::year_month_day{std::chrono::year{2026} / 12 / (d + 1)}};
        const kyou::reminder::DoneState today{std::chrono::year_month_day{std::chrono::year{2026} / 12 / d}};
        views.push_back(kyou::reminder::make_view(rules, jst_at(2026, 12, d, 20, 0), {}));
        views.push_back(kyou::reminder::make_view(rules, jst_at(2026, 12, d, 20, 0), done));
        views.push_back(kyou::reminder::make_view(rules, jst_at(2026, 12, d, 7, 0), {}));
        views.push_back(kyou::reminder::make_view(rules, jst_at(2026, 12, d, 7, 0), today));
    }
    std::string all = "今日明日なし済";
    // 知らせの帯: 1 週間の前の晩と当日の朝
    for (unsigned d = 14; d <= 20; d++)
        for (const int h : {7, 20})
            if (const auto n = kyou::reminder::make_notice(rules, jst_at(2026, 12, d, h, 0))) all += n->text + n->short_text;
    for (const auto& v : views) {
        all += v.header + v.message + v.note;
        for (const auto* day : {&v.today, &v.tomorrow})
            for (const auto& item : day->items) all += item.name;
    }
    EXPECT_EQ(missing_glyphs(all), "") << "scripts/run.sh font を実行する";
}
