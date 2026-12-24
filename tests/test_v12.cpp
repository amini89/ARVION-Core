#include "arvion/chain/block_header.hpp"

#include <array>
#include <cassert>
#include <cstdint>
#include <iostream>

int main() {
    using namespace arvion::chain;

    static_assert(kBlockHeaderSize == 128);

    BlockHeader genesis;
    genesis.version = kBlockHeaderVersion;
    genesis.height = 0;
    genesis.timestamp = 1'800'000'000ULL;
    genesis.merkle_root[0] = 0xA5;
    genesis.nonce = 0x0102030405060708ULL;
    genesis.compact_target = 0x1D00FFFFU;
    genesis.mix_hash[0] = 0xCC;
    genesis.mix_hash[31] = 0xDD;

    assert(validate_block_header_structure(genesis) == HeaderValidationError::none);

    const auto encoded = encode_block_header(genesis);
    assert(encoded.size() == kBlockHeaderSize);

    // Check fixed offsets and little-endian integer encoding.
    assert(encoded[0] == 1 && encoded[1] == 0 && encoded[2] == 0 && encoded[3] == 0);
    assert(encoded[4] == 0 && encoded[11] == 0);
    assert(encoded[12] == static_cast<std::uint8_t>(genesis.timestamp & 0xFFU));
    assert(encoded[52] == 0xA5);
    assert(encoded[84] == 0x08 && encoded[91] == 0x01);
    assert(encoded[92] == 0xFF && encoded[93] == 0xFF);
    assert(encoded[94] == 0x00 && encoded[95] == 0x1D);
    assert(encoded[96] == 0xCC && encoded[127] == 0xDD);

    const auto decoded = decode_block_header(encoded);
    assert(decoded.has_value());
    assert(decoded->version == genesis.version);
    assert(decoded->height == genesis.height);
    assert(decoded->timestamp == genesis.timestamp);
    assert(decoded->previous_block_hash == genesis.previous_block_hash);
    assert(decoded->merkle_root == genesis.merkle_root);
    assert(decoded->nonce == genesis.nonce);
    assert(decoded->compact_target == genesis.compact_target);
    assert(decoded->mix_hash == genesis.mix_hash);

    assert(!decode_block_header(std::span<const std::uint8_t>(encoded.data(), 127)));
    std::array<std::uint8_t, 129> oversized{};
    assert(!decode_block_header(oversized));

    BlockHeader regular = genesis;
    regular.height = 1;
    regular.previous_block_hash[0] = 0x42;
    assert(validate_block_header_structure(regular) == HeaderValidationError::none);

    BlockHeader bad_version = genesis;
    bad_version.version = 2;
    assert(validate_block_header_structure(bad_version) ==
           HeaderValidationError::unsupported_version);

    BlockHeader bad_time = genesis;
    bad_time.timestamp = 0;
    assert(validate_block_header_structure(bad_time) ==
           HeaderValidationError::zero_timestamp);

    BlockHeader bad_genesis = genesis;
    bad_genesis.previous_block_hash[0] = 1;
    assert(validate_block_header_structure(bad_genesis) ==
           HeaderValidationError::genesis_has_previous_hash);

    BlockHeader missing_parent = regular;
    missing_parent.previous_block_hash = {};
    assert(validate_block_header_structure(missing_parent) ==
           HeaderValidationError::non_genesis_missing_previous_hash);

    std::cout << "ARVION block header tests passed\n";
}
