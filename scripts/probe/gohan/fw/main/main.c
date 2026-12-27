// go-han の取得の試し(phase11 Step 0): 大きさ、TLS の間のヒープ、スタック。接続先・トークン・中身はログに出さない
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/time.h>
#include <time.h>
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
#include "esp_timer.h"
#include "esp_wifi.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "nvs_flash.h"
#ifdef PROBE_HAS_TARGET
#include "probe_target.h"  // PROBE_URL、PROBE_TOKEN、PROBE_CA(空なら証明書の一式を使う)、PROBE_DATE
#else
#define PROBE_URL ""
#define PROBE_TOKEN ""
#define PROBE_CA ""
#define PROBE_DATE "2026-12-27"
#endif

static volatile int s_never = 0;  // 0 のまま。使わないコードをリンクに残す
static volatile int s_got_ip = 0;
static volatile int s_done = 0;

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

static void heap(const char* at) {
    printf("probe: heap %s free %u largest %u min %u\n", at, (unsigned)heap_caps_get_free_size(MALLOC_CAP_8BIT),
           (unsigned)heap_caps_get_largest_free_block(MALLOC_CAP_8BIT), (unsigned)heap_caps_get_minimum_free_size(MALLOC_CAP_8BIT));
}

#if PROBE_LEVEL >= 1
static void fetch(void) {
    static char body[8192];
    esp_http_client_config_t c = {.url = PROBE_URL "/api/meals?date=" PROBE_DATE "&days=3", .timeout_ms = 15000};
    if (PROBE_CA[0]) { c.cert_pem = PROBE_CA; c.common_name = "mock.test"; }
    else c.crt_bundle_attach = esp_crt_bundle_attach;
    int64_t t0 = esp_timer_get_time();
    esp_http_client_handle_t h = esp_http_client_init(&c);
    esp_http_client_set_header(h, "Authorization", "Bearer " PROBE_TOKEN);
    esp_err_t e = esp_http_client_open(h, 0);
    int n = 0;
    if (e == ESP_OK) {
        esp_http_client_fetch_headers(h);
        heap("tls connected");
        n = esp_http_client_read_response(h, body, sizeof body - 1);
    }
    int status = esp_http_client_get_status_code(h);
    body[n > 0 ? n : 0] = 0;
    cJSON* j = n > 0 ? cJSON_Parse(body) : NULL;
    int dates = cJSON_IsObject(j) ? cJSON_GetArraySize(j) : -1;
    heap("json parsed");
    cJSON_Delete(j);
    esp_http_client_cleanup(h);
    printf("probe: fetch %s status %d bytes %d dates %d in %lld ms\n", esp_err_to_name(e), status, n, dates,
           (esp_timer_get_time() - t0) / 1000);
}
#endif

static void task(void* a) {
#if PROBE_LEVEL >= 1
    heap("before");
#ifdef PROBE_EXPIRY
    // 時計を、同期の前(1970 年)・今・10 年後にして、つながるかを見る
    const struct { const char* name; time_t t; } at[] = {{"1970", 0}, {"now", PROBE_EXPIRY}, {"+10y", PROBE_EXPIRY + 315360000}};
    for (int i = 0; i < 3; i++) {
        struct timeval tv = {.tv_sec = at[i].t};
        settimeofday(&tv, NULL);
        printf("probe: clock %s\n", at[i].name);
        fetch();
    }
#else
    for (int i = 0; i < 3; i++) fetch();
#endif
    heap("after");
    printf("probe: fetch task stack used %u of 10240\n", 10240 - (unsigned)uxTaskGetStackHighWaterMark(NULL));
#endif
    s_done = 1;
    vTaskDelete(NULL);
}

#if PROBE_LEVEL >= 2
static esp_err_t on_get(httpd_req_t* r) { return httpd_resp_sendstr(r, "ok"); }
static void start_web(void) {
    httpd_handle_t s = NULL;
    httpd_config_t c = HTTPD_DEFAULT_CONFIG();
    httpd_uri_t u = {.uri = "/", .method = HTTP_GET, .handler = on_get};
    if (httpd_start(&s, &c) == ESP_OK) httpd_register_uri_handler(s, &u);
    heap("web server started");
}
#endif

void app_main(void) {
    esp_log_level_set("*", ESP_LOG_ERROR);
    ESP_ERROR_CHECK(nvs_flash_init());
    ESP_ERROR_CHECK(esp_netif_init());
    ESP_ERROR_CHECK(esp_event_loop_create_default());
    ESP_ERROR_CHECK(esp_event_handler_register(IP_EVENT, ESP_EVENT_ANY_ID, on_ip, NULL));
    if (s_never) start_wifi(PROBE_LEVEL >= 2 ? WIFI_MODE_APSTA : WIFI_MODE_STA);
    start_openeth();
    for (int i = 0; i < 200 && !s_got_ip; i++) vTaskDelay(pdMS_TO_TICKS(100));
    if (s_never) {
        esp_sntp_config_t sc = ESP_NETIF_SNTP_DEFAULT_CONFIG("10.0.2.2");
        esp_netif_sntp_init(&sc);
    }
    printf("probe: ip %d\n", s_got_ip);
#if PROBE_LEVEL >= 2
    start_web();
#endif
    xTaskCreate(task, "fetch", 10240, NULL, 5, NULL);
    while (!s_done) vTaskDelay(pdMS_TO_TICKS(100));
    printf("probe: done\n");
}
