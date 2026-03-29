#include "../include/net_win.hpp"

#include <array>
#include <cstdlib>
#include <iostream>
#include <string>

// Lesson 02: 阻塞式 Echo 客户端，配合 Lesson 01 使用。
int main(int argc, char** argv) {
    net::Wsa wsa;
    std::string ip = argc > 1 ? argv[1] : "127.0.0.1";
    const uint16_t port = argc > 2 ? static_cast<uint16_t>(std::atoi(argv[2])) : 9000;

    net::Socket s(::socket(AF_INET, SOCK_STREAM, IPPROTO_TCP));
    sockaddr_in addr = net::make_addr(ip, port);
    if (connect(s.fd, reinterpret_cast<sockaddr*>(&addr), sizeof(addr)) != 0) {
        std::cerr << "connect failed: " << net::wsa_error() << "\n";
        return 1;
    }

    // 从标准输入逐行发送，并打印服务器回显。
    std::array<char, 1024> buf{};
    for (std::string line; std::getline(std::cin, line);) {
        send(s.fd, line.data(), static_cast<int>(line.size()), 0);
        int n = recv(s.fd, buf.data(), static_cast<int>(buf.size()), 0);
        if (n <= 0) break;
        std::cout << "echo: " << std::string_view(buf.data(), n) << "\n";
    }
}
