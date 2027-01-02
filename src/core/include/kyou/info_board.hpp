#pragma once

#include <string>
#include <utility>

#include "kyou/notice.hpp"

// 情報の画面(REQ-014。phase12b Step 0 の決めること 6)、REQ-025)。家のネットワークから設定画面を開くための、QR コードか、
// 本体の名前とアドレスと、本体のパスワードを出す。Enter で切り替える。知らせは出さない
namespace kyou::info {

struct View {
    std::string name;     // "kyou-7f3a"。画面では ".local" を付ける
    std::string address;  // "192.168.1.23"。空なら、Wi-Fi が切れている
    std::string password = {};  // 本体のパスワード(設定画面のログインに使う)。空なら、設定画面は使えない
    bool qr = false;            // QR コードを出す。name・address・password があるときだけ
    bool operator==(const View&) const = default;
};

// スマートフォンのカメラで読むと、設定画面を開いてログインする QR コードの中身: "http://kyou-7f3a.local/#k7m2x9pf3w"。
// # から後ろはブラウザの中だけで使い、通信には乗らない。読み取るのは src/firmware/main/pages/home.html
std::string login_url(const View& view);

class Board : public Feature {
public:
    explicit Board(std::string name) { view_.name = std::move(name); }
    void set_password(std::string password) { view_.password = std::move(password); }
    void set_address(std::string address) { view_.address = std::move(address); }

    void collect(std::optional<std::chrono::sys_seconds>, std::vector<Notice>&) const override {}
    EnterResult confirm(const Notice&, std::optional<std::chrono::sys_seconds>) override { return {}; }
    EnterResult enter(std::optional<std::chrono::sys_seconds>) override;  // QR コードと文字を切り替える
    void leave() override { text_ = false; }
    void fill(Screen& screen, std::optional<std::chrono::sys_seconds>) const override;
    bool shows_band() const override { return false; }  // 帯で下の行が隠れないように

private:
    bool can_show_qr() const { return !view_.address.empty() && !view_.password.empty(); }

    View view_;
    bool text_ = false;  // 文字を選んでいる
};

}  // namespace kyou::info
