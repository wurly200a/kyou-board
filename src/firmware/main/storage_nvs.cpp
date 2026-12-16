#include "storage_nvs.hpp"

#include <cstdio>

#include "nvs.h"
#include "nvs_flash.h"

namespace kyou::fw {

namespace {

constexpr const char* kNamespace = "kyou";

}  // namespace

std::optional<std::string> NvsStorage::read(std::string_view key) {
    nvs_handle_t h;
    // 一度も書いていなければ名前空間がなく、ここで失敗する
    if (nvs_open(kNamespace, NVS_READONLY, &h) != ESP_OK) return std::nullopt;
    const std::string k(key);
    std::optional<std::string> value;
    size_t size = 0;  // 終わりの '\0' を含む
    if (nvs_get_str(h, k.c_str(), nullptr, &size) == ESP_OK && size > 0) {
        std::string s(size, '\0');
        if (nvs_get_str(h, k.c_str(), s.data(), &size) == ESP_OK) {
            s.resize(size - 1);
            value = std::move(s);
        }
    }
    nvs_close(h);
    return value;
}

bool NvsStorage::write(std::string_view key, std::string_view value) {
    nvs_handle_t h;
    if (nvs_open(kNamespace, NVS_READWRITE, &h) != ESP_OK) return false;
    const bool ok = nvs_set_str(h, std::string(key).c_str(), std::string(value).c_str()) == ESP_OK &&
                    nvs_commit(h) == ESP_OK;
    nvs_close(h);
    return ok;
}

bool init_nvs() {
    esp_err_t err = nvs_flash_init();
    if (err == ESP_ERR_NVS_NO_FREE_PAGES || err == ESP_ERR_NVS_NEW_VERSION_FOUND) {
        std::printf("kyou-board storage: nvs unusable (%s), erasing\n", esp_err_to_name(err));
        err = nvs_flash_erase();
        if (err == ESP_OK) err = nvs_flash_init();
    }
    if (err != ESP_OK) std::printf("kyou-board storage: nvs not available (%s)\n", esp_err_to_name(err));
    return err == ESP_OK;
}

}  // namespace kyou::fw
