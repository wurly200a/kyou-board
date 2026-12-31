#pragma once

#include <string>
#include <utility>

#include "kyou/notice.hpp"

// 情報の画面(REQ-014。phase12b Step 0 の決めること 6)。家のネットワークの中での、本体の名前とアドレスと、本体のパスワードを出す。知らせは出さない
namespace kyou::info {

struct View {
    std::string name;     // "kyou-7f3a"。画面では ".local" を付ける
    std::string address;  // "192.168.1.23"。空なら、Wi-Fi が切れている
    std::string password = {};  // 本体のパスワード(設定画面のログインに使う)。空なら、設定画面は使えない
    bool operator==(const View&) const = default;
};

class Board : public Feature {
public:
    explicit Board(std::string name) { view_.name = std::move(name); }
    void set_password(std::string password) { view_.password = std::move(password); }
    void set_address(std::string address) { view_.address = std::move(address); }

    void collect(std::optional<std::chrono::sys_seconds>, std::vector<Notice>&) const override {}
    EnterResult confirm(const Notice&, std::optional<std::chrono::sys_seconds>) override { return {}; }
    EnterResult enter(std::optional<std::chrono::sys_seconds>) override { return {}; }
    void fill(Screen& screen, std::optional<std::chrono::sys_seconds>) const override;
    bool shows_band() const override { return false; }  // 帯で下の行が隠れないように

private:
    View view_;
};

}  // namespace kyou::info
