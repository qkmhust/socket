#include "../include/net_win.hpp"

#include <array>
#include <iostream>
#include <string>
#include <string_view>

// Lesson 08: 最小 HTTP 服务端，演示 socket 到应用协议的映射。
int main() {
    net::Wsa wsa;
    net::Socket server(::socket(AF_INET, SOCK_STREAM, IPPROTO_TCP));
    if (!server) return 1;
    sockaddr_in addr = net::make_addr("0.0.0.0", 8080);
    if (bind(server.fd, reinterpret_cast<sockaddr*>(&addr), sizeof(addr)) != 0) return 1;
    if (listen(server.fd, SOMAXCONN) != 0) return 1;
    std::cout << "http server on 8080\n";

    // 固定响应体，便于先理解 HTTP 报文结构。
    const std::string body = "{\"ok\":true,\"name\":\"cpp20\"}";
    const std::string res =
        "HTTP/1.1 200 OK\r\nContent-Type: application/json\r\n"
        "Content-Length: " +
        std::to_string(body.size()) + "\r\nConnection: close\r\n\r\n" + body;

    for (;;) {
        // 读取请求首行并回固定 JSON。
        net::Socket client(accept(server.fd, nullptr, nullptr));
        if (!client) continue;
        std::array<char, 1024> req{};
        int n = recv(client.fd, req.data(), static_cast<int>(req.size()), 0);
        if (n <= 0) continue;
        std::string_view line(req.data(), static_cast<size_t>(n));
        std::cout << "req: " << line.substr(0, line.find("\r\n")) << "\n";
        send(client.fd, res.data(), static_cast<int>(res.size()), 0);
    }
}
