#ifndef TUTORIAL_CODEC_HPP
#define TUTORIAL_CODEC_HPP

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <string>
#include <string_view>
#include <vector>

namespace tutorial {

// 长度前缀编码：4 字节大端长度 + payload。
inline std::vector<std::byte> pack(std::string_view msg) {
    uint32_t n = static_cast<uint32_t>(msg.size());
    std::vector<std::byte> out(4 + n);
    out[0] = std::byte((n >> 24) & 0xFF);
    out[1] = std::byte((n >> 16) & 0xFF);
    out[2] = std::byte((n >> 8) & 0xFF);
    out[3] = std::byte(n & 0xFF);
    std::memcpy(out.data() + 4, msg.data(), n);
    return out;
}

// 增量解包：缓冲区数据不足时返回 false，够一包就吐出一条消息。
inline bool try_unpack(std::vector<std::byte>& in, std::string& out) {
    if (in.size() < 4) return false;
    uint32_t n = (uint32_t(in[0]) << 24) | (uint32_t(in[1]) << 16) |
                 (uint32_t(in[2]) << 8) | uint32_t(in[3]);
    if (in.size() < 4 + n) return false;
    out.assign(reinterpret_cast<const char*>(in.data() + 4), n);
    in.erase(in.begin(), in.begin() + 4 + n);
    return true;
}

}  // namespace tutorial

#endif
