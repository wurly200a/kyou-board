// 設定画面と保存の試し(phase12 Step 0): 大きさ、Web サーバのヒープ、認証、NVS の容量と電源断。値はすべて架空
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "cJSON.h"
#include "esp_crt_bundle.h"
#include "esp_eth.h"
#include "esp_eth_mac_openeth.h"
#include "esp_event.h"
#include "esp_heap_caps.h"
#include "esp_http_client.h"
#include "esp_http_server.h"
#include "esp_log.h"
#include "esp_netif.h"
#include "esp_netif_sntp.h"
#include "esp_random.h"
#include "esp_system.h"
#include "esp_wifi.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "lwip/sockets.h"
#include "nvs.h"
#include "nvs_flash.h"
#if PROBE_LEVEL >= 2
#include "mdns.h"
#endif

static volatile int s_never = 0;  // 0 のまま。QEMU で動かせないコードをリンクに残す
static volatile int s_got_ip = 0;
static esp_err_t s_nvs_init;
static void on_ip(void* a, esp_event_base_t b, int32_t id, void* d) { s_got_ip = 1; }

static void start_wifi(wifi_mode_t mode) {
    esp_netif_create_default_wifi_sta();
    if (mode != WIFI_MODE_STA) esp_netif_create_default_wifi_ap();
    wifi_init_config_t cfg = WIFI_INIT_CONFIG_DEFAULT();
    esp_wifi_init(&cfg);
    wifi_config_t wc = {0};
    esp_wifi_set_mode(mode);
    esp_wifi_set_config(WIFI_IF_STA, &wc);
    if (mode != WIFI_MODE_STA) esp_wifi_set_config(WIFI_IF_AP, &wc);
    esp_wifi_start();
    if (mode != WIFI_MODE_STA) {
        uint16_t n = 10;
        static wifi_ap_record_t ap[10];
        esp_wifi_scan_start(NULL, true);
        esp_wifi_scan_get_ap_records(&n, ap);
    }
}

static void start_openeth(void) {
    esp_netif_config_t cfg = ESP_NETIF_DEFAULT_ETH();
    esp_netif_t* netif = esp_netif_new(&cfg);
    eth_mac_config_t mac_config = ETH_MAC_DEFAULT_CONFIG();
    eth_phy_config_t phy_config = ETH_PHY_DEFAULT_CONFIG();
    phy_config.autonego_timeout_ms = 100;
    esp_eth_config_t config = ETH_DEFAULT_CONFIG(esp_eth_mac_new_openeth(&mac_config), esp_eth_phy_new_dp83848(&phy_config));
    esp_eth_handle_t eth = NULL;
    ESP_ERROR_CHECK(esp_eth_driver_install(&config, &eth));
    ESP_ERROR_CHECK(esp_netif_attach(netif, esp_eth_new_netif_glue(eth)));
    ESP_ERROR_CHECK(esp_eth_start(eth));
}

static void https_client(void) {
    esp_http_client_config_t c = {.url = "https://example.com/", .crt_bundle_attach = esp_crt_bundle_attach};
    esp_http_client_handle_t h = esp_http_client_init(&c);
    esp_http_client_perform(h);
    cJSON_Delete(cJSON_Parse("{}"));
    esp_http_client_cleanup(h);
}

#if PROBE_LEVEL >= 1
#define PASSWORD "probe-pass"
extern const uint8_t page_start[] asm("_binary_page_html_gz_start");
extern const uint8_t page_end[] asm("_binary_page_html_gz_end");
static char s_session[33];

static bool header_is(httpd_req_t* r, const char* name, const char* want) {
    char v[128];
    return httpd_req_get_hdr_value_str(r, name, v, sizeof v) == ESP_OK && strcmp(v, want) == 0;
}
static bool logged_in(httpd_req_t* r) {
    char v[40];
    size_t n = sizeof v;
    return s_session[0] && httpd_req_get_cookie_val(r, "sid", v, &n) == ESP_OK && strcmp(v, s_session) == 0;
}
// 別のサイトからの書き込み(CSRF)を断る: Origin があれば http://<Host> と同じであること
static bool same_origin(httpd_req_t* r) {
    char host[96], want[112];
    if (httpd_req_get_hdr_value_len(r, "Origin") == 0) return true;
    if (httpd_req_get_hdr_value_str(r, "Host", host, sizeof host) != ESP_OK) return false;
    snprintf(want, sizeof want, "http://%s", host);
    return header_is(r, "Origin", want);
}
static esp_err_t deny(httpd_req_t* r, const char* status) {
    httpd_resp_set_status(r, status);
    return httpd_resp_sendstr(r, status);
}
static int body(httpd_req_t* r, char* buf, int cap) {
    if (r->content_len >= cap) return -1;
    int got = 0;
    while (got < r->content_len) {
        int n = httpd_req_recv(r, buf + got, r->content_len - got);
        if (n <= 0) return -1;
        got += n;
    }
    buf[got] = 0;
    return got;
}
static esp_err_t get_page(httpd_req_t* r) {
    httpd_resp_set_type(r, "text/html; charset=utf-8");
    httpd_resp_set_hdr(r, "Content-Encoding", "gzip");
    return httpd_resp_send(r, (const char*)page_start, page_end - page_start);
}
static esp_err_t post_login(httpd_req_t* r) {
    char b[64];
    if (body(r, b, sizeof b) < 0 || strcmp(b, PASSWORD) != 0) return deny(r, "401 Unauthorized");
    uint32_t v[4];
    esp_fill_random(v, sizeof v);
    snprintf(s_session, sizeof s_session, "%08lx%08lx%08lx%08lx", (unsigned long)v[0], (unsigned long)v[1], (unsigned long)v[2], (unsigned long)v[3]);
    char c[96];
    snprintf(c, sizeof c, "sid=%s; HttpOnly; SameSite=Strict; Path=/", s_session);
    httpd_resp_set_hdr(r, "Set-Cookie", c);
    return httpd_resp_sendstr(r, "ok");
}
static esp_err_t get_settings(httpd_req_t* r) {
    if (!logged_in(r)) return deny(r, "401 Unauthorized");
    static char v[4000];
    size_t n = sizeof v;
    nvs_handle_t h;
    v[0] = 0;
    if (nvs_open("probe", NVS_READONLY, &h) == ESP_OK) { if (nvs_get_str(h, "settings", v, &n) != ESP_OK) v[0] = 0; nvs_close(h); }
    return httpd_resp_sendstr(r, v);
}
static esp_err_t put_settings(httpd_req_t* r) {
    if (!logged_in(r)) return deny(r, "401 Unauthorized");
    if (!same_origin(r)) return deny(r, "403 Forbidden");
    static char b[4000];
    if (body(r, b, sizeof b) < 0) return deny(r, "400 Bad Request");
    nvs_handle_t h;
    ESP_ERROR_CHECK(nvs_open("probe", NVS_READWRITE, &h));
    esp_err_t e = nvs_set_str(h, "settings", b);
    if (e == ESP_OK) e = nvs_commit(h);
    nvs_close(h);
    return e == ESP_OK ? httpd_resp_sendstr(r, "saved") : deny(r, "500 Internal Server Error");
}
static esp_err_t get_heap(httpd_req_t* r) {
    char t[160];
    snprintf(t, sizeof t, "free %u min %u httpd-stack-left %u nvs-init %s", (unsigned)heap_caps_get_free_size(MALLOC_CAP_8BIT),
             (unsigned)heap_caps_get_minimum_free_size(MALLOC_CAP_8BIT), (unsigned)uxTaskGetStackHighWaterMark(NULL), esp_err_to_name(s_nvs_init));
    return httpd_resp_sendstr(r, t);
}

// 電源断: 中身のそろった文字列を書き続ける。止めて起動し直し、古いほうか新しいほうがそのまま読めるかを見る
#define CUT_SIZE 2000
static void fill(char* s, unsigned i) {
    int n = sprintf(s, "%08u ", i);
    memset(s + n, 'a' + i % 26, CUT_SIZE - n);
    s[CUT_SIZE] = 0;
}
static void cut_task(void* a) {
    static char s[CUT_SIZE + 1];
    nvs_handle_t h;
    ESP_ERROR_CHECK(nvs_open("cut", NVS_READWRITE, &h));
    for (unsigned i = (unsigned)(uintptr_t)a;; i++) {
        fill(s, i);
        esp_err_t e = nvs_set_str(h, "v", s);
        if (e == ESP_OK) e = nvs_commit(h);
        if (e != ESP_OK) printf("probe: cut write %s\n", esp_err_to_name(e));
        vTaskDelay(1);
    }
}
static esp_err_t get_cut(httpd_req_t* r) {  // 読んで確かめ、続きから書き始める
    static char s[CUT_SIZE + 1], want[CUT_SIZE + 1];
    size_t n = sizeof s;
    nvs_handle_t h;
    char t[96] = "none";
    unsigned i = 0;
    if (nvs_open("cut", NVS_READONLY, &h) == ESP_OK) {
        esp_err_t e = nvs_get_str(h, "v", s, &n);
        nvs_close(h);
        if (e == ESP_OK) {
            i = strtoul(s, NULL, 10);
            fill(want, i);
            snprintf(t, sizeof t, "%s %u", strcmp(s, want) == 0 ? "intact" : "BROKEN", i);
        } else snprintf(t, sizeof t, "LOST %s", esp_err_to_name(e));
    }
    xTaskCreate(cut_task, "cut", 4096, (void*)(uintptr_t)(i + 1), 3, NULL);
    return httpd_resp_sendstr(r, t);
}
// 容量: 今の「済み」・予定・設定・収集ルール・ローカル版の予定に当たる大きさの文字列を並べて書き直し、そのあと小さい値で埋める
static esp_err_t get_capacity(httpd_req_t* r) {
    nvs_handle_t h;
    ESP_ERROR_CHECK(nvs_open("cap", NVS_READWRITE, &h));
    static const struct { const char* key; int size; } item[] = {{"state", 20}, {"meals", 300}, {"settings", 2000}, {"rules", 3900}, {"plans", 3900}};
    static char b[4000];
    int writes = 0;
    esp_err_t first = ESP_OK;
    for (int k = 0; k < 15 && first == ESP_OK; k++)
        for (int i = 0; i < 5 && first == ESP_OK; i++) {
            memset(b, 'a' + k, item[i].size);
            b[item[i].size] = 0;
            if ((first = nvs_set_str(h, item[i].key, b)) == ESP_OK) writes++;
        }
    int keys = 0;
    esp_err_t e = ESP_OK;
    static char s[500];
    memset(s, 'x', sizeof s - 1);
    while (keys < 200) { char k[12]; sprintf(k, "k%d", keys); if ((e = nvs_set_str(h, k, s)) != ESP_OK) break; keys++; }
    nvs_commit(h);
    nvs_close(h);
    char t[200];
    snprintf(t, sizeof t, "realistic set: %d of 75 writes, %s; then filled with %d x 500 bytes until %s", writes, esp_err_to_name(first), keys, esp_err_to_name(e));
    return httpd_resp_sendstr(r, t);
}
// 容量(phase13): ?rounds=<回数>&sizes=<大きさ,...> の文字列を並べて書き直し、最後に全部読んで確かめる
static esp_err_t get_sizes(httpd_req_t* r) {
    char q[120], v[90];
    int size[10], n = 0, rounds = 0, writes = 0, intact = 0;
    if (httpd_req_get_url_query_str(r, q, sizeof q) != ESP_OK || httpd_query_key_value(q, "rounds", v, sizeof v) != ESP_OK) return deny(r, "400 Bad Request");
    rounds = atoi(v);
    if (httpd_query_key_value(q, "sizes", v, sizeof v) != ESP_OK) return deny(r, "400 Bad Request");
    for (char* t = strtok(v, ","); t && n < 10; t = strtok(NULL, ",")) size[n++] = atoi(t);
    static char b[4001], got[4001];
    nvs_handle_t h;
    ESP_ERROR_CHECK(nvs_open("sizes", NVS_READWRITE, &h));
    esp_err_t e = ESP_OK;
    for (int k = 0; k < rounds && e == ESP_OK; k++)
        for (int i = 0; i < n && e == ESP_OK; i++) {
            char key[8];
            sprintf(key, "v%d", i);
            memset(b, 'a' + k % 26, size[i]);
            b[size[i]] = 0;
            if ((e = nvs_set_str(h, key, b)) == ESP_OK) e = nvs_commit(h);
            if (e == ESP_OK) writes++;
        }
    for (int i = 0; i < n; i++) {
        char key[8];
        size_t len = sizeof got;
        sprintf(key, "v%d", i);
        if (nvs_get_str(h, key, got, &len) == ESP_OK && (int)len == size[i] + 1) intact++;
    }
    nvs_close(h);
    snprintf(q, sizeof q, "%d of %d writes, %s, %d of %d readable", writes, rounds * n, esp_err_to_name(e), intact, n);
    return httpd_resp_sendstr(r, q);
}
static esp_err_t get_unfill(httpd_req_t* r) {
    nvs_handle_t h;
    if (nvs_open("cap", NVS_READWRITE, &h) == ESP_OK) { nvs_erase_all(h); nvs_commit(h); nvs_close(h); }
    return httpd_resp_sendstr(r, "ok");
}

static void start_web(void) {
    httpd_handle_t s = NULL;
    httpd_config_t c = HTTPD_DEFAULT_CONFIG();
    c.max_uri_handlers = 12;
    c.lru_purge_enable = true;
    c.stack_size = 6144;
    ESP_ERROR_CHECK(httpd_start(&s, &c));
    const httpd_uri_t u[] = {
        {.uri = "/", .method = HTTP_GET, .handler = get_page}, {.uri = "/login", .method = HTTP_POST, .handler = post_login},
        {.uri = "/api/settings", .method = HTTP_GET, .handler = get_settings}, {.uri = "/api/settings", .method = HTTP_PUT, .handler = put_settings},
        {.uri = "/probe/heap", .method = HTTP_GET, .handler = get_heap}, {.uri = "/probe/cut", .method = HTTP_GET, .handler = get_cut},
        {.uri = "/probe/capacity", .method = HTTP_GET, .handler = get_capacity}, {.uri = "/probe/unfill", .method = HTTP_GET, .handler = get_unfill},
        {.uri = "/probe/sizes", .method = HTTP_GET, .handler = get_sizes}};
    for (int i = 0; i < sizeof u / sizeof u[0]; i++) ESP_ERROR_CHECK(httpd_register_uri_handler(s, &u[i]));
}

// 初期設定のとき、どの名前にも本体のアドレスを答える(つないだ端末で設定画面が自動で開くようにするため)
static void captive_dns(void* a) {
    int s = socket(AF_INET, SOCK_DGRAM, 0);
    struct sockaddr_in at = {.sin_family = AF_INET, .sin_port = htons(53), .sin_addr.s_addr = htonl(INADDR_ANY)}, from;
    bind(s, (struct sockaddr*)&at, sizeof at);
    for (;;) {
        uint8_t q[300];
        socklen_t fl = sizeof from;
        int n = recvfrom(s, q, sizeof q - 16, 0, (struct sockaddr*)&from, &fl);
        if (n < 12) continue;
        q[2] = 0x81; q[3] = 0x80; q[6] = 0; q[7] = 1; q[8] = q[9] = q[10] = q[11] = 0;
        const uint8_t ans[16] = {0xc0, 12, 0, 1, 0, 1, 0, 0, 0, 0, 0, 4, 192, 168, 4, 1};
        memcpy(q + n, ans, 16);
        sendto(s, q, n + 16, 0, (struct sockaddr*)&from, fl);
    }
}
#endif

void app_main(void) {
    esp_log_level_set("*", ESP_LOG_ERROR);
    s_nvs_init = nvs_flash_init();
    printf("probe: nvs init %s reset reason %d\n", esp_err_to_name(s_nvs_init), esp_reset_reason());
    ESP_ERROR_CHECK(esp_netif_init());
    ESP_ERROR_CHECK(esp_event_loop_create_default());
    ESP_ERROR_CHECK(esp_event_handler_register(IP_EVENT, ESP_EVENT_ANY_ID, on_ip, NULL));
    if (s_never) {
        start_wifi(PROBE_LEVEL >= 1 ? WIFI_MODE_APSTA : WIFI_MODE_STA);
        https_client();
        esp_sntp_config_t sc = ESP_NETIF_SNTP_DEFAULT_CONFIG("10.0.2.2");
        esp_netif_sntp_init(&sc);
    }
    start_openeth();
    for (int i = 0; i < 200 && !s_got_ip; i++) vTaskDelay(pdMS_TO_TICKS(50));
#if PROBE_LEVEL >= 1
    if (s_never) captive_dns(NULL);
    printf("probe: heap before web %u\n", (unsigned)heap_caps_get_free_size(MALLOC_CAP_8BIT));
    start_web();
    printf("probe: heap after web %u\n", (unsigned)heap_caps_get_free_size(MALLOC_CAP_8BIT));
#endif
#if PROBE_LEVEL >= 2
    ESP_ERROR_CHECK(mdns_init());
    mdns_hostname_set("kyou-board");
    printf("probe: heap after mdns %u\n", (unsigned)heap_caps_get_free_size(MALLOC_CAP_8BIT));
#endif
    printf("probe: ready\n");
}
