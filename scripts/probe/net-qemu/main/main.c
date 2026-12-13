// QEMU の open_eth で DHCP → SNTP。Wi-Fi のコードも(実行はしないが)リンクして、両方を入れたときのサイズを見る
#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include "esp_event.h"
#include "esp_netif.h"
#include "esp_timer.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#ifndef PROBE_MINIMAL
#include "esp_eth.h"
#include "esp_eth_mac_openeth.h"
#include "esp_netif_sntp.h"
#include "esp_wifi.h"
#include "nvs_flash.h"

static volatile int s_use_wifi = 0;  // 0 のまま。Wi-Fi のコードをリンクに残すため
static volatile int s_got_ip = 0;

static void on_ip(void* arg, esp_event_base_t base, int32_t id, void* data) {
    ip_event_got_ip_t* e = (ip_event_got_ip_t*)data;
    printf("probe: got ip " IPSTR " at %lld ms\n", IP2STR(&e->ip_info.ip), esp_timer_get_time() / 1000);
    s_got_ip = 1;
}

static void start_wifi(void) {
    esp_netif_create_default_wifi_sta();
    wifi_init_config_t cfg = WIFI_INIT_CONFIG_DEFAULT();
    ESP_ERROR_CHECK(esp_wifi_init(&cfg));
    wifi_config_t wc = {0};
    ESP_ERROR_CHECK(esp_wifi_set_mode(WIFI_MODE_STA));
    ESP_ERROR_CHECK(esp_wifi_set_config(WIFI_IF_STA, &wc));
    ESP_ERROR_CHECK(esp_wifi_start());
    esp_wifi_connect();
}

static void start_openeth(void) {
    esp_netif_config_t cfg = ESP_NETIF_DEFAULT_ETH();
    esp_netif_t* netif = esp_netif_new(&cfg);
    eth_mac_config_t mac_config = ETH_MAC_DEFAULT_CONFIG();
    eth_phy_config_t phy_config = ETH_PHY_DEFAULT_CONFIG();
    phy_config.autonego_timeout_ms = 100;
    esp_eth_mac_t* mac = esp_eth_mac_new_openeth(&mac_config);
    esp_eth_phy_t* phy = esp_eth_phy_new_dp83848(&phy_config);
    esp_eth_config_t config = ETH_DEFAULT_CONFIG(mac, phy);
    esp_eth_handle_t eth = NULL;
    ESP_ERROR_CHECK(esp_eth_driver_install(&config, &eth));
    ESP_ERROR_CHECK(esp_netif_attach(netif, esp_eth_new_netif_glue(eth)));
    ESP_ERROR_CHECK(esp_eth_start(eth));
}
#endif

void app_main(void) {
    printf("probe: start\n");
#ifdef PROBE_MINIMAL
    printf("probe: minimal\n");
#else
    ESP_ERROR_CHECK(nvs_flash_init());
    ESP_ERROR_CHECK(esp_netif_init());
    ESP_ERROR_CHECK(esp_event_loop_create_default());
    ESP_ERROR_CHECK(esp_event_handler_register(IP_EVENT, ESP_EVENT_ANY_ID, on_ip, NULL));
    if (s_use_wifi) start_wifi(); else start_openeth();
    for (int i = 0; i < 200 && !s_got_ip; i++) vTaskDelay(pdMS_TO_TICKS(100));
    if (!s_got_ip) { printf("probe: no ip\n"); return; }
    printf("probe: sntp server %s\n", PROBE_NTP_SERVER);
    esp_sntp_config_t sc = ESP_NETIF_SNTP_DEFAULT_CONFIG(PROBE_NTP_SERVER);
    esp_netif_sntp_init(&sc);
    int64_t t0 = esp_timer_get_time();
    if (esp_netif_sntp_sync_wait(pdMS_TO_TICKS(20000)) != ESP_OK) {
        printf("probe: sntp timeout\n");
        return;
    }
    printf("probe: synced in %lld ms\n", (esp_timer_get_time() - t0) / 1000);
    time_t now = time(NULL);
    struct tm tm;
    char buf[64];
    gmtime_r(&now, &tm);
    strftime(buf, sizeof buf, "%Y-%m-%d %H:%M:%S", &tm);
    printf("probe: utc %s\n", buf);
    setenv("TZ", "JST-9", 1);
    tzset();
    localtime_r(&now, &tm);
    strftime(buf, sizeof buf, "%Y-%m-%d %H:%M:%S %Z", &tm);
    printf("probe: jst %s\n", buf);
#endif
    printf("probe: done\n");
}
