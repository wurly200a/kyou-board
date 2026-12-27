// go-han の画面(phase11b。案は docs/images/mockups/phase11/)。中身は core の kyou::meals::Board が作り、ここは配置と絵だけ
#include "draw.hpp"
#include "icons.hpp"

namespace kyou::ui {

namespace {

constexpr int kFirstX = 26;     // 日の右から、1 人目
constexpr int kPersonStride = 26;  // 昼・夕の絵 24 + 間 2
constexpr int kMarkStride = 12;

}  // namespace

void draw_meals(lv_obj_t* parent, const meals::View& view, bool band) {
    if (!view.lines[0].empty()) {
        label(parent, "ごはんの予定", 0, 0);
        bar(parent, 0, 14, kWidth, 1);
        label(parent, view.lines[0].c_str(), 0, 18);
        label(parent, view.lines[1].c_str(), 0, 33);
        return;
    }
    // 帯が出ている間は、横線をなくして行を詰め、3 日とも見せる(phase11b Step 0 の決めること 2)
    const int top = band ? 12 : 16, pitch = band ? 12 : 16;
    for (std::size_t n = 0; n < view.columns.size(); n++) {
        const auto& name = view.columns[n].name;
        label(parent, name.c_str(), kFirstX + static_cast<int>(n) * kPersonStride + (2 * kMarkStride - text_width(name)) / 2, band ? -1 : 0);
    }
    if (!band) bar(parent, 0, 14, kWidth, 1);
    for (int d = 0; d < meals::kDays; d++) {
        const int y = top + d * pitch;
        label(parent, view.days[d].c_str(), 0, band ? y - 1 : y);
        for (std::size_t n = 0; n < view.columns.size(); n++) {
            const auto& col = view.columns[n];
            for (int m = 0; m < 2; m++) {
                const int x = kFirstX + static_cast<int>(n) * kPersonStride + m * kMarkStride;
                const bool changed = col.changed[d][m];
                if (changed) bar(parent, x - 1, y, kMarkStride + 1, band ? 12 : 13);
                image(parent, meal_image(m ? col.days[d].dinner : col.days[d].lunch, changed), x, band ? y : y + 1);
            }
        }
    }
}

}  // namespace kyou::ui
