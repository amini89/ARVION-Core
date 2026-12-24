#include "arvion/chain/block.hpp"

#include <cassert>
#include <cstdint>
#include <iostream>
#include <string>

using namespace arvion::chain;

namespace {

Hash256 filled(std::uint8_t value) {
    Hash256 hash{};
    hash.fill(value);
    return hash;
}

std::string hex(const Hash256& hash) {
    constexpr char digits[] = "0123456789abcdef";
    std::string result;
    result.reserve(hash.size() * 2);
    for (const auto byte : hash) {
        result.push_back(digits[byte >> 4U]);
        result.push_back(digits[byte & 0x0FU]);
    }
    return result;
}

} // namespace

int main() {
    BlockHeader header;
    header.version = kBlockHeaderVersion;
    header.height = 42;
    header.timestamp = 123'456;
    header.previous_block_hash = filled(0x11);
    header.merkle_root = filled(0x22);
    header.nonce = 0x0123456789ABCDEFULL;
    header.compact_target = 0x1D00FFFFU;
    header.mix_hash = filled(0x33);

    BlockError error = BlockError::none;
    const auto seal_hash = compute_kawpow_header_hash(header, &error);
    assert(seal_hash && error == BlockError::none);
    assert(hex(*seal_hash) ==
           "282ca023ec19e609f872208389046f297ea6cbe9a88fa56a807fd5400d8b5645");

    // KAWPOW's input hash deliberately excludes the miner-controlled nonce and
    // mix hash. Changing either witness field must not change the seal hash.
    auto changed_witness = header;
    changed_witness.nonce ^= 0xFF;
    changed_witness.mix_hash = filled(0x44);
    const auto same_seal_hash = compute_kawpow_header_hash(changed_witness, &error);
    assert(same_seal_hash && *same_seal_hash == *seal_hash);

    // Header identity does commit to the complete serialized header, including
    // nonce and mix hash, so distinct witnesses have distinct block IDs.
    const auto block_id = compute_block_id(header);
    const auto changed_block_id = compute_block_id(changed_witness);
    assert(block_id && changed_block_id && *block_id != *changed_block_id);

    auto changed_height = header;
    ++changed_height.height;
    const auto new_height_hash = compute_kawpow_header_hash(changed_height);
    assert(new_height_hash && *new_height_hash != *seal_hash);

    auto changed_target = header;
    ++changed_target.compact_target;
    const auto new_target_hash = compute_kawpow_header_hash(changed_target);
    assert(new_target_hash && *new_target_hash != *seal_hash);

    const auto encoded = encode_block_header(header);
    const auto decoded = decode_block_header(encoded);
    assert(decoded && decoded->mix_hash == header.mix_hash);
    assert(decoded->nonce == header.nonce);

    std::cout << "ARVION KAWPOW header commitment tests passed\n";
}
