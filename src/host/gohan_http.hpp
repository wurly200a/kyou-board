#pragma once

#include <netdb.h>
#include <sys/socket.h>
#include <sys/time.h>
#include <unistd.h>

#include <cstdlib>
#include <string>

#include "kyou/clock.hpp"
#include "kyou/meals_board.hpp"

namespace kyou::host {

// 模擬サーバ(scripts/lib/gohan_mock.py)から予定を取る。http だけで、実サーバには使わない(phase11b Step 0 の決めること 9)。
// base: "http://127.0.0.1:8080"
inline meals::Fetched fetch_meals(const std::string& base, std::chrono::sys_seconds now) {
    meals::Fetched out;
    const std::string scheme = "http://";
    const auto colon = base.rfind(':');
    if (base.compare(0, scheme.size(), scheme) != 0 || colon < scheme.size()) return out;
    const std::string host = base.substr(scheme.size(), colon - scheme.size()), port = base.substr(colon + 1);
    addrinfo hints{}, *addr = nullptr;
    hints.ai_socktype = SOCK_STREAM;
    if (getaddrinfo(host.c_str(), port.c_str(), &hints, &addr) != 0) return out;
    const int fd = socket(addr->ai_family, addr->ai_socktype, addr->ai_protocol);
    const timeval timeout{2, 0};
    setsockopt(fd, SOL_SOCKET, SO_RCVTIMEO, &timeout, sizeof timeout);
    const auto today = to_jst(now).date;
    std::string reply;
    if (fd >= 0 && connect(fd, addr->ai_addr, addr->ai_addrlen) == 0) {
        const std::string request = "GET " + meals::request_path(today) + " HTTP/1.0\r\nAuthorization: Bearer mock-token\r\n\r\n";
        if (send(fd, request.data(), request.size(), MSG_NOSIGNAL) == static_cast<ssize_t>(request.size())) {
            char buf[2048];
            for (ssize_t n; (n = recv(fd, buf, sizeof buf, 0)) > 0;) reply.append(buf, n);
        }
    }
    if (fd >= 0) close(fd);
    freeaddrinfo(addr);
    const auto space = reply.find(' '), body = reply.find("\r\n\r\n");
    if (space == std::string::npos || body == std::string::npos) return out;
    const int status = std::atoi(reply.c_str() + space);
    if (status == 401 || status == 403) out.status = meals::Fetched::Status::Denied;
    if (status == 200) out.plan = meals::parse_plan(reply.substr(body + 4), today);
    if (out.plan) out.status = meals::Fetched::Status::Ok;
    return out;
}

}  // namespace kyou::host
