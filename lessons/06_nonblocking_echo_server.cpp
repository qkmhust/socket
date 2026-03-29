#include "../include/net_win.hpp"

#include <array>
#include <chrono>
#include <iostream>
#include <thread>
#include <vector>

// Lesson 06: 非阻塞 Echo，展示轮询驱动模型。
int main() {
    net::Wsa wsa;
    net::Socket server(::socket(AF_INET, SOCK_STREAM, IPPROTO_TCP));
    if (!server) return 1;
    net::set_nonblocking(server.fd, true);
    sockaddr_in addr = net::make_addr("0.0.0.0", 9003);
    if (bind(server.fd, reinterpret_cast<sockaddr*>(&addr), sizeof(addr)) != 0) return 1;
    if (listen(server.fd, SOMAXCONN) != 0) return 1;

    std::vector<SOCKET> clients;
    std::array<char, 1024> buf{};
    std::cout << "nonblocking echo on 9003\n";

    for (;;) {
        // 非阻塞 accept：有连接就接，没有就继续。
        SOCKET c = accept(server.fd, nullptr, nullptr);
        if (c != INVALID_SOCKET) {
            net::set_nonblocking(c, true);
            clients.push_back(c);
        }

        // 非阻塞 recv：可读就回显，不可读就跳过。
        for (size_t i = 0; i < clients.size();) {
            int n = recv(clients[i], buf.data(), static_cast<int>(buf.size()), 0);
            if (n > 0) {
                send(clients[i], buf.data(), n, 0);
                ++i;
                continue;
            }
            int err = WSAGetLastError();
            if (n == 0 || (err != WSAEWOULDBLOCK && err != WSAEINTR)) {
                closesocket(clients[i]);
                std::swap(clients[i], clients.back());
                clients.pop_back();
                continue;
            }
            ++i;
        }

        // 小睡避免空轮询占满 CPU。
        std::this_thread::sleep_for(std::chrono::milliseconds(10));
    }
}
