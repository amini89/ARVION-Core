#pragma once

#include "arvion/chain/block_header.hpp"
#include "arvion/chain/transaction.hpp"

#include <cstddef>
#include <cstdint>
#include <optional>
#include <span>
#include <vector>

namespace arvion::chain {

inline constexpr std::size_t kMaximumBlockSize = 4U * 1024U * 1024U;
inline constexpr std::size_t kMaximumBlockTransactions = 100'000U;

struct Block {
    BlockHeader header{};
    std::vector<Transaction> transactions;
};

enum class BlockError {
    none,
    invalid_header,
    empty_transactions,
    too_many_transactions,
    invalid_transaction,
    transaction_too_large,
    block_too_large,
    malformed_encoding,
    non_canonical_integer,
    trailing_data,
    hash_unavailable,
    duplicate_transaction_id,
    mutated_merkle_tree,
    merkle_root_mismatch
};

// Canonical wire format: 96-byte header, CompactSize transaction count,
// then repeated CompactSize transaction length + canonical transaction bytes.
[[nodiscard]] std::optional<std::vector<std::uint8_t>>
encode_block(const Block& block, BlockError* error = nullptr);

[[nodiscard]] std::optional<Block>
decode_block(std::span<const std::uint8_t> bytes,
             BlockError* error = nullptr);

// Block ID is SHA256d of the canonical 96-byte header only.
[[nodiscard]] std::optional<Hash256>
compute_block_id(const BlockHeader& header, BlockError* error = nullptr);

// Checks unique transaction IDs, rejects mutated Merkle trees, and compares
// the computed root with the header commitment. This is not full block validation.
[[nodiscard]] BlockError validate_block_merkle(const Block& block);

} // namespace arvion::chain
