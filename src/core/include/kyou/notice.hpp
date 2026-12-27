#pragma once

#include <chrono>
#include <optional>
#include <string>
#include <vector>

// 知らせの共通の仕組み(REQ-009。phase11a Step 0 の決めること 1・3・6)。
// 起きたことをためておく列は持たない。機能(Feature)に「今出すべき知らせ」を毎回聞き、優先順に並べる。
// 確認したかどうかは、各機能が自分の状態(ゴミ出しなら「済み」)として持つので、重なっても取りこぼさない
namespace kyou {

// 知らせの種類。並びが優先順(先頭がいちばん先)
enum class NoticeKind { Garbage, Rain, Meal };

struct Notice {
    NoticeKind kind;
    std::string text;        // 帯に出す文: "明日 資源・枝木"
    std::string short_text;  // text が帯に入らないときの文: "明日 資源ほか"
    bool operator==(const Notice&) const = default;
};

// 画面の下の帯
struct Band {
    std::string text;
    std::string more;  // ほかの知らせの件数: "+1"。なければ空
    bool operator==(const Band&) const = default;
};

// Enter を受けた結果
struct EnterResult {
    bool changed = false;  // 状態を変えたか
    std::string log;       // ログの行
};

// 画面と知らせを持つ機能(ゴミ出しなど)
class Feature {
public:
    virtual ~Feature() = default;
    // 今出すべき知らせを out に足す。確認したものは出さない
    virtual void collect(std::optional<std::chrono::sys_seconds> now, std::vector<Notice>& out) const = 0;
    // 自分の知らせが帯に出ているときの Enter。次の collect から、その知らせを出さない
    virtual EnterResult confirm(const Notice& notice, std::optional<std::chrono::sys_seconds> now) = 0;
    // 知らせが何も出ていないとき、自分の画面での Enter
    virtual EnterResult enter(std::optional<std::chrono::sys_seconds> now) = 0;
};

// 画面のフォントでの幅(px)。12 px の等幅のフォントで、ASCII は 6、ほかは 12
int text_width(const std::string& utf8);

inline constexpr int kBandWidth = 126;  // 帯の中で文に使える幅(px)

// 並べ終えた知らせの先頭を帯にする。知らせがなければ nullopt
std::optional<Band> make_band(const std::vector<Notice>& sorted);

}  // namespace kyou
