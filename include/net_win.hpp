#ifndef NET_WIN_HPP
#define NET_WIN_HPP

#include <winsock2.h>
#include <ws2tcpip.h>

#include <cstdint>
#include <cstring>
#include <iostream>
#include <stdexcept>
#include <string>
#include <string_view>

namespace net {

// WSA 的生命周期守卫：构造时初始化，析构时清理。
struct Wsa {
    Wsa() {
        WSADATA d{};
        if (WSAStartup(MAKEWORD(2, 2), &d) != 0) {
            throw std::runtime_error("WSAStartup failed");
        }
    }
    ~Wsa() { WSACleanup(); }
};

// 轻量 RAII socket 包装，避免忘记 closesocket。
struct Socket {
    SOCKET fd = INVALID_SOCKET;
    Socket() = default;
    explicit Socket(SOCKET s) : fd(s) {}
    ~Socket() { reset(); }
    Socket(Socket&& o) noexcept : fd(o.fd) { o.fd = INVALID_SOCKET; }
    Socket& operator=(Socket&& o) noexcept {
        if (this != &o) {
            reset();
            fd = o.fd;
            o.fd = INVALID_SOCKET;
        }
        return *this;
    }
    Socket(const Socket&) = delete;
    Socket& operator=(const Socket&) = delete;
    void reset() {
        if (fd != INVALID_SOCKET) {
            closesocket(fd);
            fd = INVALID_SOCKET;
        }
    }
    explicit operator bool() const { return fd != INVALID_SOCKET; }
};

// 由 ip+port 生成 IPv4 地址结构。
inline sockaddr_in make_addr(std::string_view ip, uint16_t port) {
    sockaddr_in a{};
    a.sin_family = AF_INET;
    a.sin_port = htons(port);
    inet_pton(AF_INET, std::string(ip).c_str(), &a.sin_addr);
    return a;
}

// 切换阻塞/非阻塞模式。
inline void set_nonblocking(SOCKET s, bool on = true) {
    u_long mode = on ? 1UL : 0UL;
    ioctlsocket(s, FIONBIO, &mode);
}

// 返回最近一次 WinSock 错误码，便于打印定位。
inline std::string wsa_error() {
    return "WSA error=" + std::to_string(WSAGetLastError());
}

}  // namespace net

#endif
