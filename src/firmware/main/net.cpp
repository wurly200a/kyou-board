#include "net.hpp"

#include <atomic>
#include <chrono>
#include <cstdio>

#include "esp_eth.h"
#include "esp_eth_mac_openeth.h"
#include "esp_event.h"
#include "esp_netif.h"
#include "esp_netif_sntp.h"
#include "esp_timer.h"

namespace kyou::fw {

namespace {

constexpr int kNotSyncedAfterMs = 30000;  // phase07 Step 0 の決めること 2

std::atomic<bool> s_synced{false};

class SntpClock : public Clock {
public:
    std::optional<std::chrono::sys_seconds> now() const override {
        if (!s_synced.load()) return std::nullopt;
        return std::chrono::floor<std::chrono::seconds>(std::chrono::system_clock::now());
    }
};

void on_got_ip(void*, esp_event_base_t, int32_t, void* data) {
    const auto* e = static_cast<ip_event_got_ip_t*>(data);
    std::printf("kyou-board net: got ip " IPSTR "\n", IP2STR(&e->ip_info.ip));
    // SNTP は IP を得てから始める。先に始めると最初の要求が失敗し、再試行(既定 15 秒)まで待つ(phase07 Step 3 で測った)
    esp_netif_sntp_start();
}

void on_sync(struct timeval*) {
    const bool first = !s_synced.exchange(true);
    // 同期のあとも SNTP は定期的に合わせ直す(ESP-IDF の既定は 1 時間ごと)。ログは最初の 1 回だけ
    if (first) {
        if (const auto now = clock().now()) std::printf("%s\n", time_synced_message(*now).c_str());
    }
}

void on_not_synced_timer(void*) {
    if (!s_synced.load()) std::printf("%s\n", time_not_synced_message().c_str());
}

void start_openeth() {
    esp_netif_config_t cfg = ESP_NETIF_DEFAULT_ETH();
    esp_netif_t* netif = esp_netif_new(&cfg);
    eth_mac_config_t mac_config = ETH_MAC_DEFAULT_CONFIG();
    eth_phy_config_t phy_config = ETH_PHY_DEFAULT_CONFIG();
    phy_config.autonego_timeout_ms = 100;  // QEMU の open_eth では待たなくてよい(ESP-IDF の protocol_examples_common と同じ)
    esp_eth_mac_t* mac = esp_eth_mac_new_openeth(&mac_config);
    esp_eth_phy_t* phy = esp_eth_phy_new_dp83848(&phy_config);
    esp_eth_config_t config = ETH_DEFAULT_CONFIG(mac, phy);
    esp_eth_handle_t eth = nullptr;
    ESP_ERROR_CHECK(esp_eth_driver_install(&config, &eth));
    ESP_ERROR_CHECK(esp_netif_attach(netif, esp_eth_new_netif_glue(eth)));
    ESP_ERROR_CHECK(esp_eth_start(eth));
    std::printf("kyou-board net: open_eth (qemu)\n");
}

}  // namespace

const Clock& clock() {
    static SntpClock c;
    return c;
}

void start_network_and_time(bool on_qemu) {
    ESP_ERROR_CHECK(esp_netif_init());
    ESP_ERROR_CHECK(esp_event_loop_create_default());
    ESP_ERROR_CHECK(esp_event_handler_register(IP_EVENT, IP_EVENT_ETH_GOT_IP, on_got_ip, nullptr));
    if (on_qemu) {
        start_openeth();
    } else {
        std::printf("kyou-board net: none\n");
    }

    // QEMU は外のネットワークに頼らない(テストを安定させる。phase07 Step 0 の決めること 6)
    esp_sntp_config_t sntp = on_qemu ? esp_sntp_config_t ESP_NETIF_SNTP_DEFAULT_CONFIG("10.0.2.2")
                                     : esp_sntp_config_t ESP_NETIF_SNTP_DEFAULT_CONFIG_MULTIPLE(
                                           2, ESP_SNTP_SERVER_LIST("ntp.nict.jp", "pool.ntp.org"));
    sntp.sync_cb = on_sync;
    sntp.start = false;  // on_got_ip で始める
    ESP_ERROR_CHECK(esp_netif_sntp_init(&sntp));

    esp_timer_create_args_t args = {};
    args.callback = on_not_synced_timer;
    args.name = "not_synced";
    esp_timer_handle_t timer = nullptr;
    ESP_ERROR_CHECK(esp_timer_create(&args, &timer));
    ESP_ERROR_CHECK(esp_timer_start_once(timer, int64_t(kNotSyncedAfterMs) * 1000));
}

}  // namespace kyou::fw
