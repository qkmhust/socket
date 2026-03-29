#include "../include/net_win.hpp"
#include "../include/tutorial_codec.hpp"

#include <array>
#include <chrono>
#include <iostream>
#include <string>
#include <unordered_map>
#include <vector>

// Lesson 09: 整合版服务端（连接管理 + 协议解包 + 心跳超时 + 广播）。
int main() {
    using namespace std::chrono;
    net::Wsa wsa;
    net::Socket server(::socket(AF_INET, SOCK_STREAM, IPPROTO_TCP));
    if (!server) return 1;
    sockaddr_in addr = net::make_addr("0.0.0.0", 9010);
    if (bind(server.fd, reinterpret_cast<sockaddr*>(&addr), sizeof(addr)) != 0) return 1;
    if (listen(server.fd, SOMAXCONN) != 0) return 1;
    std::vector<SOCKET> peers;
    // 每个连接一份接收缓冲，支持拆包。
    std::unordered_map<SOCKET, std::vector<std::byte>> inbox;
    // 记录最近活跃时间，用于超时剔除。
    std::unordered_map<SOCKET, steady_clock::time_point> alive;
    std::array<char, 1024> tmp{};
    std::cout << "project server on 9010\n";

    // O(1) 删除连接：尾交换 + pop。
    auto drop = [&](size_t i) {
        closesocket(peers[i]);
        inbox.erase(peers[i]);
        alive.erase(peers[i]);
        std::swap(peers[i], peers.back());
        peers.pop_back();
    };

    for (;;) {
        // 用 select 统一处理新连接与客户端可读事件。
        fd_set rset;
        FD_ZERO(&rset);
        FD_SET(server.fd, &rset);
        for (auto p : peers) FD_SET(p, &rset);
        timeval tv{1, 0};
        if (select(0, &rset, nullptr, nullptr, &tv) < 0) continue;

        if (FD_ISSET(server.fd, &rset)) {
            SOCKET c = accept(server.fd, nullptr, nullptr);
            if (c != INVALID_SOCKET) {
                peers.push_back(c);
                alive[c] = steady_clock::now();
                net::set_nonblocking(c, true);
            }
        }

        for (size_t i = 0; i < peers.size();) {
            SOCKET p = peers[i];
            if (FD_ISSET(p, &rset)) {
                int n = recv(p, tmp.data(), static_cast<int>(tmp.size()), 0);
                if (n <= 0) {
                    drop(i);
                    continue;
                }
                inbox[p].insert(inbox[p].end(), reinterpret_cast<std::byte*>(tmp.data()),
                                reinterpret_cast<std::byte*>(tmp.data() + n));
                alive[p] = steady_clock::now();
                // 每次尽量解出全部完整消息。
                for (std::string msg; tutorial::try_unpack(inbox[p], msg);) {
                    if (msg == "PING") send(p, reinterpret_cast<char*>(tutorial::pack("PONG").data()), 8, 0);
                    if (msg.starts_with("MSG ")) {
                        auto out = tutorial::pack("FROM " + std::to_string(p) + ": " + msg.substr(4));
                        for (auto q : peers) send(q, reinterpret_cast<const char*>(out.data()), static_cast<int>(out.size()), 0);
                    }
                }
            }
            if (steady_clock::now() - alive[p] > 20s) {
                drop(i);
                continue;
            }
            ++i;
        }
    }
}
