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
    merkle_root_mismatch,
    invalid_coinbase,
    coinbase_not_first,
    coinbase_height_mismatch,
    null_prevout_in_regular_transaction,
    coinbase_reward_exceeded,
    money_range,
    chain_link_mismatch,
    transaction_validation_failed,
    invalid_block_undo,
    invalid_genesis
};

// Canonical wire format: 128-byte header, CompactSize transaction count,
// then repeated CompactSize transaction length + canonical transaction bytes.
[[nodiscard]] std::optional<std::vector<std::uint8_t>>
encode_block(const Block& block, BlockError* error = nullptr);

[[nodiscard]] std::optional<Block>
decode_block(std::span<const std::uint8_t> bytes,
             BlockError* error = nullptr);

// Builds a candidate genesis block with the proposed founder allocation.
// The founder locking script, timestamp, and nonce are explicit inputs; a
// network genesis hash is not final until these values are publicly fixed.
[[nodiscard]] std::optional<Block>
make_genesis_block(std::span<const std::uint8_t> founder_locking_script,
                   std::uint64_t timestamp,
                   std::uint64_t nonce,
                   BlockError* error = nullptr);

// Block ID is SHA256d of the complete canonical 128-byte header.
[[nodiscard]] std::optional<Hash256>
compute_block_id(const BlockHeader& header, BlockError* error = nullptr);

// KAWPOW input hash: SHA256d(version | previous hash | Merkle root |
// timestamp | compact target | height). The 64-bit nonce and 32-byte mix
// hash are deliberately excluded and supplied separately to the PoW verifier.
[[nodiscard]] std::optional<Hash256>
compute_kawpow_header_hash(const BlockHeader& header,
                           BlockError* error = nullptr);

// Checks unique transaction IDs, rejects mutated Merkle trees, and compares
// the computed root with the header commitment.
[[nodiscard]] BlockError validate_block_merkle(const Block& block);

// v0.20 coinbase format: exactly one null-prevout input, final sequence, and
// an eight-byte little-endian block-height commitment in its unlocking script.
[[nodiscard]] std::vector<std::uint8_t>
coinbase_height_commitment(std::uint64_t height);

[[nodiscard]] bool
is_coinbase_transaction(const Transaction& transaction) noexcept;

[[nodiscard]] BlockError validate_block_coinbase(const Block& block);

// total_fees must come from a separately validated transaction-state pass.
// This helper checks only that coinbase outputs do not exceed subsidy + fees.
[[nodiscard]] BlockError validate_coinbase_reward(const Block& block,
                                                  std::uint64_t total_fees);

} // namespace arvion::chain
