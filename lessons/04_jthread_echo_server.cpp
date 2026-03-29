#include "../include/net_win.hpp"

#include <array>
#include <iostream>
#include <stop_token>
#include <thread>
#include <vector>

// Lesson 04: 使用 jthread 为每个连接分配一个工作线程。
int main() {
    net::Wsa wsa;
    net::Socket server(::socket(AF_INET, SOCK_STREAM, IPPROTO_TCP));
    if (!server) return 1;
    sockaddr_in addr = net::make_addr("0.0.0.0", 9002);
    if (bind(server.fd, reinterpret_cast<sockaddr*>(&addr), sizeof(addr)) != 0) return 1;
    if (listen(server.fd, SOMAXCONN) != 0) return 1;

    std::vector<std::jthread> workers;
    std::cout << "jthread echo on 9002\n";

    // 主线程只负责 accept，业务收发交给工作线程。
    for (;;) {
        net::Socket client(accept(server.fd, nullptr, nullptr));
        if (!client) continue;
        SOCKET fd = client.fd;
        client.fd = INVALID_SOCKET;
        workers.emplace_back([fd](std::stop_token st) {
            net::Socket owned(fd);
            std::array<char, 1024> buf{};
            // stop_token 让线程具备可取消能力。
            while (!st.stop_requested()) {
                int n = recv(owned.fd, buf.data(), static_cast<int>(buf.size()), 0);
                if (n <= 0) break;
                send(owned.fd, buf.data(), n, 0);
            }
        });
    }
}
