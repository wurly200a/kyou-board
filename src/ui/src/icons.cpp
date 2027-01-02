// 品目のアイコン(12×12 の点の絵。# = 点灯)。絵は仮で、実機で見て直す(phase08 の Addendum)
#include "icons.hpp"

#include <array>
#include <cstring>

namespace kyou::ui {

namespace {

using Art = std::array<const char*, kIconSize>;

// 炎 = 可燃
constexpr Art kFire = {".....#......", ".....##.....", "....###.....", "....####....", "...#####.#..", "...##.####..",
                       "..###..###..", "..##....##..", "..#..##..#..", "..#.####.#..", "...######...", "....####...."};
// びん = 資源
constexpr Art kBottle = {"....####....", "....#..#....", "....####....", "....#..#....", "...#....#...", "..#......#..",
                         "..#.####.#..", "..#.#..#.#..", "..#.####.#..", "..#......#..", "..#......#..", "..########.."};
// 電球 = 不燃
constexpr Art kBulb = {"....####....", "...#....#...", "..#......#..", "..#..##..#..", "..#.#..#.#..", "...#.##.#...",
                       "....#..#....", "....####....", "....####....", "....#..#....", "....####....", ".....##....."};
// 枝 = 剪定枝木
constexpr Art kBranch = {".........#..", "....#...#...", ".....#.#..#.", "..#...##.#..", "...#..#.#...", "....#.##....",
                         ".....##.....", ".....#......", ".....#......", "....##......", "....#.......", "...##......."};

// 食事(phase11 Step 0・11b Step 0 で wurly200a が選んだ絵)
// データなし
constexpr Art kDash = {"............", "............", "............", "............", "............", "..#######...",
                        "............", "............", "............", "............", "............", "............"};
// なし
constexpr Art kCross = {"............", "............", "..#.....#...", "...#...#....", "....#.#.....", ".....#......",
                        "....#.#.....", "...#...#....", "..#.....#...", "............", "............", "............"};
// 家
constexpr Art kHouse = {".....#......", "....###.....", "...#####....", "..#######...", ".#########..", "###########.",
                        "..#######...", "..###.###...", "..##...##...", "..##...##...", "..##...##...", "............"};
// 弁当(包み)
constexpr Art kBento = {".##.....##..", "..##...##...", "...##.##....", "....###.....", "..#######...", "..##.##.##..",
                        "###.##.##.#.", "##.##.##.##.", "#.##.##.###.", ".#########..", "............", "............"};

// 天気(phase14 Step 0 の案。docs/images/mockups/phase14/screens.png)。晴れ、くもり、雨、雪
constexpr Art kSun = {".....#......", ".#...#...#..", "..#.....#...", "....###.....", "...#####....", "##.#####.##.",
                      "...#####....", "....###.....", "..#.....#...", ".#...#...#..", ".....#......", "............"};
constexpr Art kCloud = {"............", "............", "....###.....", "...#...#....", "..#.....##..", ".##.......#.",
                        "#..........#", "#..........#", "#..........#", ".##########.", "............", "............"};
constexpr Art kRain = {".....#......", "...#####....", "..#######...", ".#########..", "###########.", ".....#......",
                       ".....#......", ".....#......", ".....#......", "...#.#......", "...###......", "............"};
constexpr Art kSnow = {".....#......", "...#.#.#....", "....###.....", ".#...#...#..", "..#.###.#...", "###########.",
                       "..#.###.#...", ".#...#...#..", "....###.....", "...#.#.#....", ".....#......", "............"};

// LVGL の I1: 先頭 8 バイトがパレット(0 = 黒、1 = 白)、続いて行ごとに 2 バイト(MSB が左)
constexpr int kStride = 2;
constexpr int kBytes = 8 + kStride * kIconSize;

struct Icon {
    uint8_t data[kBytes];
    lv_image_dsc_t dsc;
};

void build(Icon& ic, const Art& art, bool inverted = false) {
    std::memset(ic.data, 0, sizeof ic.data);
    const uint32_t palette[2] = {inverted ? 0xffffffff : 0xff000000, inverted ? 0xff000000 : 0xffffffff};
    std::memcpy(ic.data, palette, sizeof palette);
    for (int y = 0; y < kIconSize; y++)
        for (int x = 0; x < kIconSize; x++)
            if (art[y][x] == '#') ic.data[8 + y * kStride + x / 8] |= 0x80 >> (x % 8);
    std::memset(&ic.dsc, 0, sizeof ic.dsc);
    ic.dsc.header.magic = LV_IMAGE_HEADER_MAGIC;
    ic.dsc.header.cf = LV_COLOR_FORMAT_I1;
    ic.dsc.header.w = kIconSize;
    ic.dsc.header.h = kIconSize;
    ic.dsc.header.stride = kStride;
    ic.dsc.data = ic.data;
    ic.dsc.data_size = sizeof ic.data;
}

}  // namespace

const lv_image_dsc_t* icon_image(reminder::Icon icon) {
    static const Art* arts[] = {nullptr, &kFire, &kBottle, &kBulb, &kBranch};  // reminder::Icon の順
    static Icon cache[5];
    static bool built = false;
    if (!built) {
        for (int i = 1; i < 5; i++) build(cache[i], *arts[i]);
        built = true;
    }
    const int i = static_cast<int>(icon);
    if (i <= 0 || i >= 5) return nullptr;
    return &cache[i].dsc;
}

const lv_image_dsc_t* meal_image(meals::Meal meal, bool inverted) {
    static const Art* arts[] = {&kDash, &kCross, &kHouse, &kBento};  // meals::Meal の順
    static Icon cache[4][2];
    static bool built = false;
    if (!built) {
        for (int i = 0; i < 4; i++)
            for (int inv = 0; inv < 2; inv++) build(cache[i][inv], *arts[i], inv);
        built = true;
    }
    return &cache[static_cast<int>(meal) & 3][inverted].dsc;
}

const lv_image_dsc_t* weather_image(weather::Sky sky) {
    static const Art* arts[] = {nullptr, &kSun, &kCloud, &kRain, &kSnow};  // weather::Sky の順
    static Icon cache[5];
    static bool built = false;
    if (!built) {
        for (int i = 1; i < 5; i++) build(cache[i], *arts[i]);
        built = true;
    }
    const int i = static_cast<int>(sky);
    if (i <= 0 || i >= 5) return nullptr;
    return &cache[i].dsc;
}

}  // namespace kyou::ui
