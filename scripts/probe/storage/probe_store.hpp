// 確認用(phase09 Step 0)。done の日付を文字列で保存する。製品のコードではない
#pragma once
#include <cstdio>
#include <cstring>
#include <string>

#include "esp_timer.h"
#include "probe_config.h"
#if PROBE_LITTLEFS
#include "cJSON.h"
#include "esp_littlefs.h"
#else
#include "nvs.h"
#include "nvs_flash.h"
#endif

namespace probe {
#if PROBE_LITTLEFS
inline bool init() {
    esp_vfs_littlefs_conf_t c = {};
    c.base_path = "/s";
    c.partition_label = "storage";
    c.format_if_mount_failed = true;
    const esp_err_t e = esp_vfs_littlefs_register(&c);
    std::printf("PROBE init littlefs: %s\n", esp_err_to_name(e));
    return e == ESP_OK;
}
inline std::string load() {
    FILE* f = std::fopen("/s/state.json", "r");
    if (!f) return "";
    char b[128] = {};
    std::fread(b, 1, sizeof b - 1, f);
    std::fclose(f);
    cJSON* j = cJSON_Parse(b);
    const cJSON* d = cJSON_GetObjectItem(j, "done");
    std::string s = cJSON_IsString(d) ? d->valuestring : "";
    cJSON_Delete(j);
    return s;
}
inline bool save(const std::string& done) {
    cJSON* j = cJSON_CreateObject();
    cJSON_AddNumberToObject(j, "version", 1);
    cJSON_AddStringToObject(j, "done", done.c_str());
    char* t = cJSON_PrintUnformatted(j);
    FILE* f = std::fopen("/s/state.tmp", "w");
    bool ok = f && std::fputs(t, f) >= 0;
    if (f) ok = std::fclose(f) == 0 && ok;
    cJSON_free(t);
    cJSON_Delete(j);
    return ok && std::rename("/s/state.tmp", "/s/state.json") == 0;
}
#else
inline bool init() {
    const esp_err_t e = nvs_flash_init();
    std::printf("PROBE init nvs: %s\n", esp_err_to_name(e));
    return e == ESP_OK;
}
inline std::string load() {
    nvs_handle_t h;
    if (nvs_open("kyou", NVS_READONLY, &h) != ESP_OK) return "";
    char b[64] = {};
    size_t n = sizeof b;
    const esp_err_t e = nvs_get_str(h, "state", b, &n);
    nvs_close(h);
    return e == ESP_OK && std::strncmp(b, "1 ", 2) == 0 ? b + 2 : "";
}
inline bool save(const std::string& done) {
    nvs_handle_t h;
    if (nvs_open("kyou", NVS_READWRITE, &h) != ESP_OK) return false;
    const bool ok = nvs_set_str(h, "state", ("1 " + done).c_str()) == ESP_OK && nvs_commit(h) == ESP_OK;
    nvs_close(h);
    return ok;
}
#endif
}  // namespace probe
