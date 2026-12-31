#include "net.hpp"

#include <algorithm>
#include <atomic>
#include <chrono>
#include <cstdio>
#include <cstring>

#include "esp_eth.h"
#include "esp_eth_mac_openeth.h"
#include "esp_event.h"
#include "esp_netif.h"
#include "esp_netif_sntp.h"
#include "esp_log.h"
#include "esp_mac.h"
#include "esp_timer.h"
#include "esp_wifi.h"
#include "mdns.h"

namespace kyou::fw {

namespace {

constexpr int kNotSyncedAfterMs = 30000;  // phase07 Step 0 の決めること 2

std::atomic<bool> s_synced{false};
std::atomic<std::uint32_t> s_ip{0};  // 今のアドレス(esp_ip4_addr_t の値)。0 = つながっていない
std::atomic<bool> s_connect{false};  // 家の Wi-Fi につなぐ(探すだけのときは false)
std::atomic<wifi::Failure> s_failure{wifi::Failure::Unknown};
std::atomic<int> s_phones{0};

class SntpClock : public Clock {
public:
    std::optional<std::chrono::sys_seconds> now() const override {
        if (!s_synced.load()) return std::nullopt;
        return std::chrono::floor<std::chrono::seconds>(std::chrono::system_clock::now());
    }
};

void on_got_ip(void*, esp_event_base_t, int32_t, void* data) {
    const auto* e = static_cast<ip_event_got_ip_t*>(data);
    s_ip = e->ip_info.ip.addr;
    std::printf("kyou-board net: got ip " IPSTR "\n", IP2STR(&e->ip_info.ip));
    // SNTP は IP を得てから始める。先に始めると最初の要求が失敗し、再試行(既定 15 秒)まで待つ(phase07 Step 3 で測った)
    esp_netif_sntp_start();
}

// アドレスを失った。QEMU の open_eth が切れたとき、または DHCP の期限が切れたとき(実機で切れたときは on_wifi_event)
void on_lost_ip(void*, esp_event_base_t, int32_t, void*) {
    if (s_ip.exchange(0) != 0) std::printf("kyou-board net: lost ip\n");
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

// つなぐ要求を出す。要求そのものが失敗すると次のきっかけ(切断のイベント)が来ないので、ログに残す
// (起きるかは不明。phase11c Step 0 の決めること 6)
void request_connect() {
    if (const esp_err_t e = esp_wifi_connect(); e != ESP_OK)
        std::printf("kyou-board net: wifi connect request failed (%s)\n", esp_err_to_name(e));
}

// 切れた理由から、ページに出す理由を選ぶ。どちらとも言えないものでは、前の理由を変えない
void note_reason(int reason) {
    switch (reason) {
        case WIFI_REASON_NO_AP_FOUND: s_failure = wifi::Failure::NotFound; break;
        case WIFI_REASON_MIC_FAILURE:
        case WIFI_REASON_4WAY_HANDSHAKE_TIMEOUT:
        case WIFI_REASON_AUTH_FAIL:
        case WIFI_REASON_HANDSHAKE_TIMEOUT: s_failure = wifi::Failure::Password; break;
        default: break;
    }
}

// Wi-Fi(実機)。SSID とパスワードはログに出さない(REQ-110)
void on_wifi_event(void*, esp_event_base_t, int32_t id, void* data) {
    if (id == WIFI_EVENT_STA_START) {
        if (s_connect) request_connect();
    } else if (id == WIFI_EVENT_STA_CONNECTED) {
        std::printf("kyou-board net: wifi connected\n");
    } else if (id == WIFI_EVENT_STA_DISCONNECTED) {
        const auto* e = static_cast<wifi_event_sta_disconnected_t*>(data);
        s_ip = 0;
        note_reason(e->reason);
        if (!s_connect) return;
        // つなぎ直しは待たずに試す(間隔を空ける必要があるかは、実機で測ってから決める)
        std::printf("kyou-board net: wifi disconnected (reason %d), retrying\n", e->reason);
        request_connect();
    } else if (id == WIFI_EVENT_AP_STACONNECTED) {
        std::printf("kyou-board net: phone joined (%d)\n", ++s_phones);
    } else if (id == WIFI_EVENT_AP_STADISCONNECTED) {
        std::printf("kyou-board net: phone left (%d)\n", --s_phones);
    }
}

// Wi-Fi のドライバの準備。最初の 1 回だけ
void init_wifi() {
    static bool done = false;
    if (done) return;
    done = true;
    // ESP-IDF の Wi-Fi ライブラリは INFO のログで SSID とルータの MAC アドレスを出す("wifi:connected with <SSID>, ...")。
    // SSID もログに出さない(ADR-0024)ので、警告以上だけにする(phase07 Step 5 の実機で見つけた)
    esp_log_level_set("wifi", ESP_LOG_WARN);
    // Wi-Fi は NVS を使う。初期化は app_main が先に行う(init_nvs。phase09)
    wifi_init_config_t init = WIFI_INIT_CONFIG_DEFAULT();
    ESP_ERROR_CHECK(esp_wifi_init(&init));
    ESP_ERROR_CHECK(esp_event_handler_register(WIFI_EVENT, ESP_EVENT_ANY_ID, on_wifi_event, nullptr));
    // 認証情報は、消したときに中身が残らないように wifi_cfg の領域だけに置く(phase12a Step 0 の決めること 1)。ドライバには保存させない
    ESP_ERROR_CHECK(esp_wifi_set_storage(WIFI_STORAGE_RAM));
}

// WPA2 / WPA3 Personal(phase12a Step 0 の決めること 2)
bool supported(wifi_auth_mode_t mode) {
    return mode == WIFI_AUTH_WPA2_PSK || mode == WIFI_AUTH_WPA_WPA2_PSK || mode == WIFI_AUTH_WPA3_PSK || mode == WIFI_AUTH_WPA2_WPA3_PSK;
}

// 名前は 32 バイト、パスワードは 64 バイトまで、終わりの NUL なしで入る
template <std::size_t N>
void copy(std::uint8_t (&to)[N], const std::string& from) {
    std::memcpy(to, from.data(), std::min(N, from.size()));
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

bool has_ip() { return s_ip != 0; }

std::string ip_address() {
    const esp_ip4_addr_t ip{s_ip};
    char text[16] = "";
    return ip.addr == 0 ? "" : esp_ip4addr_ntoa(&ip, text, sizeof text);
}

const Clock& clock() {
    static SntpClock c;
    return c;
}

wifi::Failure wifi_failure() { return s_failure; }

bool phone_joined() { return s_phones > 0; }

void connect_wifi(const std::string& ssid, const std::string& password) {
    init_wifi();
    esp_netif_create_default_wifi_sta();
    wifi_config_t config = {};
    copy(config.sta.ssid, ssid);
    copy(config.sta.password, password);
    config.sta.threshold.authmode = WIFI_AUTH_WPA2_PSK;
    config.sta.sae_pwe_h2e = WPA3_SAE_PWE_BOTH;
    s_connect = true;
    ESP_ERROR_CHECK(esp_wifi_set_mode(WIFI_MODE_STA));
    ESP_ERROR_CHECK(esp_wifi_set_config(WIFI_IF_STA, &config));
    ESP_ERROR_CHECK(esp_wifi_start());
    std::printf("kyou-board net: wifi connecting\n");
}

std::vector<wifi::Seen> scan_wifi() {
    init_wifi();
    ESP_ERROR_CHECK(esp_wifi_set_mode(WIFI_MODE_STA));
    ESP_ERROR_CHECK(esp_wifi_start());
    std::vector<wifi::Seen> seen;
    esp_err_t e = esp_wifi_scan_start(nullptr, true);
    if (e == ESP_OK) {
        std::uint16_t n = 0;
        esp_wifi_scan_get_ap_num(&n);
        // 強い順に来る。tidy で減らすので、同じ名前が重なっても足りるように少し多めに受け取る
        n = std::min<std::uint16_t>(n, 3 * wifi::kMaxSeen);
        std::vector<wifi_ap_record_t> records(n);
        e = n == 0 ? esp_wifi_clear_ap_list() : esp_wifi_scan_get_ap_records(&n, records.data());
        if (e == ESP_OK)
            for (std::size_t i = 0; i < n; i++)
                seen.push_back({reinterpret_cast<const char*>(records[i].ssid), records[i].rssi, supported(records[i].authmode)});
    }
    std::printf("kyou-board net: scan %s, %u found\n", e == ESP_OK ? "done" : esp_err_to_name(e), static_cast<unsigned>(seen.size()));
    return seen;
}

std::string device_name(bool on_board) {
    if (!on_board) return wifi::ap_name(0x7f, 0x3a);  // QEMU のスナップショットと照合できるように、決まった値にする
    std::uint8_t mac[6] = {};
    ESP_ERROR_CHECK(esp_read_mac(mac, ESP_MAC_WIFI_SOFTAP));
    return wifi::ap_name(mac[4], mac[5]);
}

void start_name(const std::string& name) {
    esp_err_t e = mdns_init();
    if (e == ESP_OK) e = mdns_hostname_set(name.c_str());
    // 名前で開けなくても、アドレスでは開けるので、動き続ける
    std::printf("kyou-board net: name %s.local %s\n", name.c_str(), e == ESP_OK ? "ready" : esp_err_to_name(e));
}

void start_access_point(const std::string& name, const std::string& password) {
    init_wifi();
    esp_netif_t* netif = esp_netif_create_default_wifi_ap();
    // つないだ端末に、開くページを知らせる(DHCP の 114 番)。文字列はドライバが持ち続けるので static
    static char page[] = "http://192.168.4.1/";
    ESP_ERROR_CHECK_WITHOUT_ABORT(esp_netif_dhcps_option(netif, ESP_NETIF_OP_SET, ESP_NETIF_CAPTIVEPORTAL_URI, page, sizeof page - 1));
    wifi_config_t config = {};
    copy(config.ap.ssid, name);
    config.ap.ssid_len = name.size();
    copy(config.ap.password, password);
    config.ap.authmode = WIFI_AUTH_WPA2_PSK;
    config.ap.max_connection = 4;
    ESP_ERROR_CHECK(esp_wifi_stop());
    ESP_ERROR_CHECK(esp_wifi_set_mode(WIFI_MODE_AP));
    ESP_ERROR_CHECK(esp_wifi_set_config(WIFI_IF_AP, &config));
    ESP_ERROR_CHECK(esp_wifi_start());
    std::printf("kyou-board net: access point ready\n");
}

void start_network_and_time(bool on_qemu) {
    ESP_ERROR_CHECK(esp_netif_init());
    ESP_ERROR_CHECK(esp_event_loop_create_default());
    ESP_ERROR_CHECK(esp_event_handler_register(IP_EVENT, IP_EVENT_ETH_GOT_IP, on_got_ip, nullptr));
    ESP_ERROR_CHECK(esp_event_handler_register(IP_EVENT, IP_EVENT_STA_GOT_IP, on_got_ip, nullptr));
    ESP_ERROR_CHECK(esp_event_handler_register(IP_EVENT, IP_EVENT_STA_LOST_IP, on_lost_ip, nullptr));
    ESP_ERROR_CHECK(esp_event_handler_register(ETH_EVENT, ETHERNET_EVENT_DISCONNECTED, on_lost_ip, nullptr));
    if (on_qemu) start_openeth();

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
