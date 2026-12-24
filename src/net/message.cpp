#include "arvion/net/message.hpp"

#include <algorithm>
#include <limits>

namespace arvion::net {
namespace {

std::uint32_t crc32(std::span<const std::uint8_t> bytes) {
    std::uint32_t crc = 0xFFFFFFFFU;
    for (const auto byte : bytes) {
        crc ^= byte;
        for (int bit = 0; bit < 8; ++bit) {
            const auto mask = static_cast<std::uint32_t>(-(static_cast<std::int32_t>(crc & 1U)));
            crc = (crc >> 1U) ^ (0xEDB88320U & mask);
        }
    }
    return ~crc;
}

void write_u32_le(std::vector<std::uint8_t>& out, std::uint32_t value) {
    for (unsigned shift = 0; shift < 32; shift += 8) {
        out.push_back(static_cast<std::uint8_t>((value >> shift) & 0xFFU));
    }
}

std::uint32_t read_u32_le(std::span<const std::uint8_t> bytes, std::size_t offset) {
    return static_cast<std::uint32_t>(bytes[offset]) |
           (static_cast<std::uint32_t>(bytes[offset + 1]) << 8U) |
           (static_cast<std::uint32_t>(bytes[offset + 2]) << 16U) |
           (static_cast<std::uint32_t>(bytes[offset + 3]) << 24U);
}

bool valid_command(const std::string& command) {
    if (command.empty() || command.size() > kCommandSize) return false;
    return std::all_of(command.begin(), command.end(), [](unsigned char c) {
        return c >= 0x21 && c <= 0x7E;
    });
}

} // namespace

std::optional<std::vector<std::uint8_t>> encode_message(const Message& message) {
    if (!valid_command(message.command) || message.payload.size() > kMaxPayloadBytes) {
        return std::nullopt;
    }

    std::vector<std::uint8_t> frame;
    frame.reserve(kHeaderSize + message.payload.size());
    frame.insert(frame.end(), kNetworkMagic.begin(), kNetworkMagic.end());

    for (std::size_t i = 0; i < kCommandSize; ++i) {
        frame.push_back(i < message.command.size()
                            ? static_cast<std::uint8_t>(message.command[i])
                            : 0U);
    }

    write_u32_le(frame, static_cast<std::uint32_t>(message.payload.size()));
    write_u32_le(frame, crc32(message.payload));
    frame.insert(frame.end(), message.payload.begin(), message.payload.end());
    return frame;
}

std::optional<Message> decode_message(std::span<const std::uint8_t> frame) {
    if (frame.size() < kHeaderSize) return std::nullopt;
    if (!std::equal(kNetworkMagic.begin(), kNetworkMagic.end(), frame.begin())) {
        return std::nullopt;
    }

    std::string command;
    bool saw_padding = false;
    for (std::size_t i = 0; i < kCommandSize; ++i) {
        const auto c = frame[4 + i];
        if (c == 0U) {
            saw_padding = true;
            continue;
        }
        if (saw_padding || c < 0x21U || c > 0x7EU) return std::nullopt;
        command.push_back(static_cast<char>(c));
    }
    if (command.empty()) return std::nullopt;

    const auto payload_size = read_u32_le(frame, 16);
    const auto expected_crc = read_u32_le(frame, 20);
    if (payload_size > kMaxPayloadBytes) return std::nullopt;
    if (frame.size() != kHeaderSize + payload_size) return std::nullopt;

    const auto payload = frame.subspan(kHeaderSize, payload_size);
    if (crc32(payload) != expected_crc) return std::nullopt;

    Message message;
    message.command = std::move(command);
    message.payload.assign(payload.begin(), payload.end());
    return message;
}

} // namespace arvion::net
