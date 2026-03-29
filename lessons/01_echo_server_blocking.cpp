#include "../include/net_win.hpp"

#include <array>
#include <cstdlib>
#include <iostream>

// Lesson 01: 最小阻塞式 Echo 服务端。
int main(int argc, char** argv) {
    net::Wsa wsa;
    const uint16_t port = argc > 1 ? static_cast<uint16_t>(std::atoi(argv[1])) : 9000;

    net::Socket server(::socket(AF_INET, SOCK_STREAM, IPPROTO_TCP));
    if (!server) return 1;
    sockaddr_in addr = net::make_addr("0.0.0.0", port);
    if (bind(server.fd, reinterpret_cast<sockaddr*>(&addr), sizeof(addr)) != 0) return 1;
    if (listen(server.fd, SOMAXCONN) != 0) return 1;
    std::cout << "echo server on " << port << "\n";

    // 外层循环：持续接入新连接。
    for (;;) {
        net::Socket client(accept(server.fd, nullptr, nullptr));
        if (!client) continue;
        std::array<char, 1024> buf{};
        // 内层循环：按连接回显数据，直到对端关闭。
        for (;;) {
            int n = recv(client.fd, buf.data(), static_cast<int>(buf.size()), 0);
            if (n <= 0) break;
            send(client.fd, buf.data(), n, 0);
        }
    }
}
