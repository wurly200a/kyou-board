#include "setup_dns.hpp"

#include <cstdio>

#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "kyou/dns_reply.hpp"
#include "lwip/sockets.h"

namespace kyou::fw {

namespace {

std::array<std::uint8_t, 4> s_address;

void dns_task(void*) {
    const int sock = socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP);
    sockaddr_in here = {};
    here.sin_family = AF_INET;
    here.sin_port = htons(53);
    here.sin_addr.s_addr = htonl(INADDR_ANY);
    if (sock < 0 || bind(sock, reinterpret_cast<sockaddr*>(&here), sizeof here) != 0) {
        std::printf("kyou-board dns: not started (errno %d)\n", errno);
        if (sock >= 0) close(sock);
        vTaskDelete(nullptr);
    }
    std::printf("kyou-board dns: ready\n");
    static std::uint8_t buf[512];
    bool first = true;
    for (;;) {
        sockaddr_in from = {};
        socklen_t from_size = sizeof from;
        const int n = recvfrom(sock, buf, sizeof buf, 0, reinterpret_cast<sockaddr*>(&from), &from_size);
        if (n < 0) {
            vTaskDelay(pdMS_TO_TICKS(100));  // 続けて失敗しても、ほかのタスクを止めない
            continue;
        }
        const auto reply = dns_reply({buf, static_cast<std::size_t>(n)}, s_address);
        if (reply.empty()) continue;
        sendto(sock, reply.data(), reply.size(), 0, reinterpret_cast<sockaddr*>(&from), from_size);
        if (first) std::printf("kyou-board dns: first answer (dns stack free %u)\n", uxTaskGetStackHighWaterMark(nullptr));
        first = false;
    }
}

}  // namespace

void start_setup_dns(std::array<std::uint8_t, 4> address) {
    s_address = address;
    if (xTaskCreate(dns_task, "setup_dns", 4096, nullptr, 5, nullptr) != pdPASS) std::printf("kyou-board dns: not started (no memory)\n");
}

}  // namespace kyou::fw
