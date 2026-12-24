#include "arvion/chain/block_header.hpp"

#include <algorithm>

namespace arvion::chain {
namespace {

void write_u32_le(std::uint8_t* out, std::uint32_t value) noexcept {
    for (unsigned i = 0; i < 4; ++i) {
        out[i] = static_cast<std::uint8_t>((value >> (i * 8U)) & 0xFFU);
    }
}

void write_u64_le(std::uint8_t* out, std::uint64_t value) noexcept {
    for (unsigned i = 0; i < 8; ++i) {
        out[i] = static_cast<std::uint8_t>((value >> (i * 8U)) & 0xFFU);
    }
}

std::uint32_t read_u32_le(const std::uint8_t* in) noexcept {
    std::uint32_t value = 0;
    for (unsigned i = 0; i < 4; ++i) {
        value |= static_cast<std::uint32_t>(in[i]) << (i * 8U);
    }
    return value;
}

std::uint64_t read_u64_le(const std::uint8_t* in) noexcept {
    std::uint64_t value = 0;
    for (unsigned i = 0; i < 8; ++i) {
        value |= static_cast<std::uint64_t>(in[i]) << (i * 8U);
    }
    return value;
}

} // namespace

std::array<std::uint8_t, kBlockHeaderSize>
encode_block_header(const BlockHeader& header) noexcept {
    std::array<std::uint8_t, kBlockHeaderSize> bytes{};
    write_u32_le(bytes.data(), header.version);
    write_u64_le(bytes.data() + 4, header.height);
    write_u64_le(bytes.data() + 12, header.timestamp);
    std::copy(header.previous_block_hash.begin(), header.previous_block_hash.end(),
              bytes.begin() + 20);
    std::copy(header.merkle_root.begin(), header.merkle_root.end(),
              bytes.begin() + 52);
    write_u64_le(bytes.data() + 84, header.nonce);
    write_u32_le(bytes.data() + 92, header.compact_target);
    std::copy(header.mix_hash.begin(), header.mix_hash.end(), bytes.begin() + 96);
    return bytes;
}

std::optional<BlockHeader>
decode_block_header(std::span<const std::uint8_t> bytes) noexcept {
    if (bytes.size() != kBlockHeaderSize) return std::nullopt;

    BlockHeader header;
    header.version = read_u32_le(bytes.data());
    header.height = read_u64_le(bytes.data() + 4);
    header.timestamp = read_u64_le(bytes.data() + 12);
    std::copy_n(bytes.begin() + 20, header.previous_block_hash.size(),
                header.previous_block_hash.begin());
    std::copy_n(bytes.begin() + 52, header.merkle_root.size(),
                header.merkle_root.begin());
    header.nonce = read_u64_le(bytes.data() + 84);
    header.compact_target = read_u32_le(bytes.data() + 92);
    std::copy_n(bytes.begin() + 96, header.mix_hash.size(), header.mix_hash.begin());
    return header;
}

bool is_zero_hash(const Hash256& hash) noexcept {
    return std::all_of(hash.begin(), hash.end(),
                       [](std::uint8_t byte) { return byte == 0; });
}

HeaderValidationError
validate_block_header_structure(const BlockHeader& header) noexcept {
    if (header.version != kBlockHeaderVersion) {
        return HeaderValidationError::unsupported_version;
    }
    if (header.timestamp == 0) {
        return HeaderValidationError::zero_timestamp;
    }
    if (header.height == 0 && !is_zero_hash(header.previous_block_hash)) {
        return HeaderValidationError::genesis_has_previous_hash;
    }
    if (header.height > 0 && is_zero_hash(header.previous_block_hash)) {
        return HeaderValidationError::non_genesis_missing_previous_hash;
    }
    return HeaderValidationError::none;
}

} // namespace arvion::chain
