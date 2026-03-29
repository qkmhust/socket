#include "../include/net_win.hpp"
#include "../include/tutorial_codec.hpp"
#include <array>
#include <iostream>
#include <stop_token>
#include <string>
#include <thread>
#include <vector>

// Lesson 10: 整合版客户端（读写分离 + 心跳 + 聊天消息）。
int main(int argc, char** argv) {
    using namespace std::chrono_literals;
    net::Wsa wsa;
    net::Socket s(::socket(AF_INET, SOCK_STREAM, IPPROTO_TCP));
    if (!s) return 1;
    sockaddr_in addr = net::make_addr("127.0.0.1", 9010);
    if (connect(s.fd, reinterpret_cast<sockaddr*>(&addr), sizeof(addr)) != 0) return 1;

    // 读线程持续接收并解包，主线程只负责发送。
    std::jthread reader([fd = s.fd](std::stop_token st) {
        std::array<char, 1024> tmp{};
        std::vector<std::byte> in;
        while (!st.stop_requested()) {
            int n = recv(fd, tmp.data(), static_cast<int>(tmp.size()), 0);
            if (n <= 0) break;
            in.insert(in.end(), reinterpret_cast<std::byte*>(tmp.data()), reinterpret_cast<std::byte*>(tmp.data() + n));
            for (std::string msg; tutorial::try_unpack(in, msg);) std::cout << msg << "\n";
        }
    });

    const std::string name = argc > 1 ? argv[1] : "guest";
    // 周期发送心跳和业务消息，便于验证完整链路。
    for (int i = 1; i <= 5; ++i) {
        auto ping = tutorial::pack("PING");
        send(s.fd, reinterpret_cast<const char*>(ping.data()), static_cast<int>(ping.size()), 0);
        auto chat = tutorial::pack("MSG " + name + " hello-" + std::to_string(i));
        send(s.fd, reinterpret_cast<const char*>(chat.data()), static_cast<int>(chat.size()), 0);
        std::this_thread::sleep_for(1s);
    }
}
