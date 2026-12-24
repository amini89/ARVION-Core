#include "arvion/chain/block.hpp"

#include <array>
#include <cstddef>
#include <string>
#include <cassert>
#include <cstdint>
#include <iostream>
#include <vector>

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
    Transaction tx;
    tx.inputs.push_back(TransactionInput{filled(0x11), 0, {0x01}, 0xFFFFFFFFU});
    tx.outputs.push_back(TransactionOutput{9'000, {0x51}});

    const auto txid = compute_transaction_id(tx);
    assert(txid);

    Block block;
    block.header.version = kBlockHeaderVersion;
    block.header.height = 0;
    block.header.timestamp = 123'456;
    block.header.merkle_root = *txid;
    block.header.nonce = 7;
    block.header.compact_target = 0;
    block.transactions.push_back(tx);

    BlockError error = BlockError::none;
    const auto encoded = encode_block(block, &error);
    assert(encoded && error == BlockError::none);
    assert(encoded->size() == kBlockHeaderSize + 1 + 1 + 62);

    const auto decoded = decode_block(*encoded, &error);
    assert(decoded && error == BlockError::none);
    assert(decoded->transactions.size() == 1);
    assert(decoded->header.timestamp == 123'456);
    assert(validate_block_merkle(*decoded) == BlockError::none);

    const auto block_id = compute_block_id(block.header, &error);
    assert(block_id && error == BlockError::none);
    assert(hex(*block_id) ==
           "cc24f0393758fff7b1f97150932d54d2e04a1161b123d49de85edf5eceb7e1a6");

    // Canonical round-trip must preserve every serialized byte.
    const auto reencoded = encode_block(*decoded, &error);
    assert(reencoded && *reencoded == *encoded);

    // A changed Merkle commitment is rejected independently of serialization.
    auto bad_merkle = block;
    bad_merkle.header.merkle_root = filled(0x99);
    assert(validate_block_merkle(bad_merkle) == BlockError::merkle_root_mismatch);

    // Duplicate transaction IDs are rejected, even when the Merkle routine
    // could otherwise produce a root for the supplied leaf list.
    auto duplicate = block;
    duplicate.transactions.push_back(tx);
    assert(validate_block_merkle(duplicate) == BlockError::duplicate_transaction_id);

    // A non-canonical CompactSize transaction count is rejected.
    auto noncanonical = *encoded;
    noncanonical.insert(noncanonical.begin() + static_cast<std::ptrdiff_t>(kBlockHeaderSize),
                        {0xFD, 0x01, 0x00});
    noncanonical.erase(noncanonical.begin() +
                       static_cast<std::ptrdiff_t>(kBlockHeaderSize + 3));
    assert(!decode_block(noncanonical, &error));
    assert(error == BlockError::non_canonical_integer);

    // Trailing bytes are not silently accepted.
    auto trailing = *encoded;
    trailing.push_back(0x00);
    assert(!decode_block(trailing, &error));
    assert(error == BlockError::trailing_data);

    // Invalid genesis linkage and empty block bodies are rejected.
    auto invalid_header = block;
    invalid_header.header.previous_block_hash = filled(0x01);
    assert(!encode_block(invalid_header, &error));
    assert(error == BlockError::invalid_header);

    Block empty;
    empty.header.timestamp = 1;
    assert(!encode_block(empty, &error));
    assert(error == BlockError::empty_transactions);

    std::cout << "ARVION block body tests passed\n";
}
