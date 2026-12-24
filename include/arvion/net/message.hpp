#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <span>
#include <string>
#include <vector>

namespace arvion::net {

inline constexpr std::array<std::uint8_t, 4> kNetworkMagic{
    0x41, 0x52, 0x56, 0x31 // "ARV1" — provisional test-network magic
};
inline constexpr std::size_t kCommandSize = 12;
inline constexpr std::size_t kHeaderSize = 24;
inline constexpr std::uint32_t kMaxPayloadBytes = 1U * 1024U * 1024U;

struct Message {
    std::string command;
    std::vector<std::uint8_t> payload;
};

// Encodes: magic[4] | command[12] | payload_size_le[4] | crc32_le[4] | payload.
// CRC32 detects accidental corruption only; it is not cryptographic authentication.
std::optional<std::vector<std::uint8_t>> encode_message(const Message& message);
std::optional<Message> decode_message(std::span<const std::uint8_t> frame);

} // namespace arvion::net
