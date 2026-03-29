#include "../include/net_win.hpp"

#include <array>
#include <chrono>
#include <iostream>
#include <thread>

// Lesson 07: 心跳客户端，周期发送 PING 检测链路存活。
int main() {
    net::Wsa wsa;
    net::Socket s(::socket(AF_INET, SOCK_STREAM, IPPROTO_TCP));
    sockaddr_in addr = net::make_addr("127.0.0.1", 9003);
    if (connect(s.fd, reinterpret_cast<sockaddr*>(&addr), sizeof(addr)) != 0) {
        std::cerr << "connect failed\n";
        return 1;
    }

    std::array<char, 64> buf{};
    for (int tick = 1; tick <= 10; ++tick) {
        // 用递增序号便于观察丢包或乱序。
        auto msg = "PING " + std::to_string(tick);
        send(s.fd, msg.data(), static_cast<int>(msg.size()), 0);
        int n = recv(s.fd, buf.data(), static_cast<int>(buf.size()), 0);
        if (n <= 0) {
            std::cout << "peer down\n";
            break;
        }
        std::cout << "heartbeat ok: " << std::string_view(buf.data(), n) << "\n";
        std::this_thread::sleep_for(std::chrono::seconds(1));
    }
}
