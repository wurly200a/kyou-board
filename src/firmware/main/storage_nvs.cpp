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
    if (nvs_open_from_partition(partition_, kNamespace, NVS_READONLY, &h) != ESP_OK) return std::nullopt;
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
    if (nvs_open_from_partition(partition_, kNamespace, NVS_READWRITE, &h) != ESP_OK) return false;
    const bool ok = nvs_set_str(h, std::string(key).c_str(), std::string(value).c_str()) == ESP_OK &&
                    nvs_commit(h) == ESP_OK;
    nvs_close(h);
    return ok;
}

namespace {

bool init_partition(const char* name) {
    esp_err_t err = nvs_flash_init_partition(name);
    if (err == ESP_ERR_NVS_NO_FREE_PAGES || err == ESP_ERR_NVS_NEW_VERSION_FOUND) {
        std::printf("kyou-board storage: %s unusable (%s), erasing\n", name, esp_err_to_name(err));
        err = nvs_flash_erase_partition(name);
        if (err == ESP_OK) err = nvs_flash_init_partition(name);
    }
    if (err != ESP_OK) std::printf("kyou-board storage: %s not available (%s)\n", name, esp_err_to_name(err));
    return err == ESP_OK;
}

}  // namespace

bool init_nvs() { return init_partition("nvs"); }

bool erase_nvs() { return nvs_flash_erase_partition("nvs") == ESP_OK; }

bool init_wifi_nvs() { return init_partition(kWifiPartition); }

bool erase_wifi_nvs() { return nvs_flash_erase_partition(kWifiPartition) == ESP_OK; }

}  // namespace kyou::fw
