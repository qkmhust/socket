#include "../include/net_win.hpp"

#include <algorithm>
#include <array>
#include <iostream>
#include <vector>

// Lesson 03: select 多路复用聊天室服务端。
int main() {
    net::Wsa wsa;
    net::Socket server(::socket(AF_INET, SOCK_STREAM, IPPROTO_TCP));
    if (!server) return 1;
    sockaddr_in addr = net::make_addr("0.0.0.0", 9001);
    if (bind(server.fd, reinterpret_cast<sockaddr*>(&addr), sizeof(addr)) != 0) return 1;
    if (listen(server.fd, SOMAXCONN) != 0) return 1;

    std::vector<SOCKET> clients;
    std::array<char, 512> buf{};
    std::cout << "chat server on 9001\n";

    for (;;) {
        // 每轮重建读事件集合。
        fd_set rset;
        FD_ZERO(&rset);
        FD_SET(server.fd, &rset);
        for (auto c : clients) FD_SET(c, &rset);
        if (select(0, &rset, nullptr, nullptr, nullptr) <= 0) continue;

        // 有新连接则接入。
        if (FD_ISSET(server.fd, &rset)) {
            SOCKET c = accept(server.fd, nullptr, nullptr);
            if (c != INVALID_SOCKET) clients.push_back(c);
        }

        // 轮询可读客户端并广播消息给其他客户端。
        for (size_t i = 0; i < clients.size();) {
            SOCKET c = clients[i];
            if (!FD_ISSET(c, &rset)) {
                ++i;
                continue;
            }
            int n = recv(c, buf.data(), static_cast<int>(buf.size()), 0);
            if (n <= 0) {
                closesocket(c);
                std::swap(clients[i], clients.back());
                clients.pop_back();
                continue;
            }
            for (auto other : clients) {
                if (other != c) send(other, buf.data(), n, 0);
            }
            ++i;
        }
    }
}
