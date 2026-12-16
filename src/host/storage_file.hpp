#pragma once

#include <filesystem>
#include <fstream>
#include <iterator>
#include <string>

#include "kyou/storage.hpp"

namespace kyou::host {

// 保存先の実装: ディレクトリの中の、キーと同じ名前のファイル(REQ-006、phase09)
class FileStorage : public Storage {
public:
    explicit FileStorage(std::filesystem::path dir) : dir_(std::move(dir)) {}

    std::optional<std::string> read(std::string_view key) override {
        std::ifstream f(dir_ / key, std::ios::binary);
        if (!f) return std::nullopt;
        std::string s(std::istreambuf_iterator<char>(f), {});
        return f.bad() ? std::nullopt : std::optional(std::move(s));
    }

    // 別の名前で書いてから置き換える(途中で止まっても、前の値が残る)
    bool write(std::string_view key, std::string_view value) override {
        std::error_code ec;
        std::filesystem::create_directories(dir_, ec);
        auto tmp = dir_ / key;
        tmp += ".tmp";
        {
            std::ofstream f(tmp, std::ios::binary | std::ios::trunc);
            f << value;
            f.close();
            if (!f) return false;
        }
        std::filesystem::rename(tmp, dir_ / key, ec);
        return !ec;
    }

private:
    std::filesystem::path dir_;
};

}  // namespace kyou::host
