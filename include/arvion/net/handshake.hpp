#pragma once
#include "arvion/net/message.hpp"
#include <cstdint>
#include <optional>
namespace arvion::net {
inline constexpr std::uint32_t kProtocolVersion=1;
[[nodiscard]] Message make_version_message(std::uint32_t version=kProtocolVersion);
[[nodiscard]] std::optional<std::uint32_t> parse_version_message(const Message&);
[[nodiscard]] Message make_ping_message(std::uint64_t nonce);
[[nodiscard]] std::optional<std::uint64_t> parse_ping_message(const Message&);
[[nodiscard]] Message make_pong_message(std::uint64_t nonce);
[[nodiscard]] std::optional<std::uint64_t> parse_pong_message(const Message&);
} // namespace arvion::net
