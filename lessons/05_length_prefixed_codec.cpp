#include <cstdint>
#include <cstring>
#include <iostream>
#include <span>
#include <string>
#include <vector>

// Lesson 05: 长度前缀协议，解决粘包/半包处理入口问题。
std::vector<std::byte> encode(std::string_view msg) {
    uint32_t n = static_cast<uint32_t>(msg.size());
    std::vector<std::byte> out(4 + n);
    out[0] = std::byte((n >> 24) & 0xFF);
    out[1] = std::byte((n >> 16) & 0xFF);
    out[2] = std::byte((n >> 8) & 0xFF);
    out[3] = std::byte(n & 0xFF);
    std::memcpy(out.data() + 4, msg.data(), n);
    return out;
}

std::string decode(std::span<const std::byte> in) {
    if (in.size() < 4) return {};
    uint32_t n = (uint32_t(in[0]) << 24) | (uint32_t(in[1]) << 16) |
                 (uint32_t(in[2]) << 8) | uint32_t(in[3]);
    if (in.size() < n + 4) return {};
    return {reinterpret_cast<const char*>(in.data() + 4), n};
}

int main() {
    // 演示单条消息编解码链路。
    auto pkt = encode("hello-cpp20");
    auto msg = decode(pkt);
    std::cout << "decoded: " << msg << "\n";
}
