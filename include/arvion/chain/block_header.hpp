#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <span>

namespace arvion::chain {

using Hash256 = std::array<std::uint8_t, 32>;

inline constexpr std::uint32_t kBlockHeaderVersion = 1;
inline constexpr std::size_t kBlockHeaderSize = 96;

// Canonical v0.12 header layout (all integers little-endian):
// version[4] | height[8] | timestamp[8] | previous_hash[32] |
// merkle_root[32] | nonce[8] | compact_target[4] = 96 bytes.
//
// compact_target is reserved for a future, fully specified difficulty format.
// No proof-of-work or block-ID hash is computed by this data-format module.
struct BlockHeader {
    std::uint32_t version{kBlockHeaderVersion};
    std::uint64_t height{0};
    std::uint64_t timestamp{0};
    Hash256 previous_block_hash{};
    Hash256 merkle_root{};
    std::uint64_t nonce{0};
    std::uint32_t compact_target{0};
};

enum class HeaderValidationError {
    none,
    unsupported_version,
    zero_timestamp,
    genesis_has_previous_hash,
    non_genesis_missing_previous_hash
};

[[nodiscard]] std::array<std::uint8_t, kBlockHeaderSize>
encode_block_header(const BlockHeader& header) noexcept;

[[nodiscard]] std::optional<BlockHeader>
decode_block_header(std::span<const std::uint8_t> bytes) noexcept;

[[nodiscard]] HeaderValidationError
validate_block_header_structure(const BlockHeader& header) noexcept;

[[nodiscard]] bool is_zero_hash(const Hash256& hash) noexcept;

} // namespace arvion::chain
