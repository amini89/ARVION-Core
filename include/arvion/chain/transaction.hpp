#pragma once

#include "arvion/chain/block_header.hpp"

#include <cstddef>
#include <cstdint>
#include <optional>
#include <span>
#include <vector>

namespace arvion::chain {

inline constexpr std::uint32_t kTransactionVersion = 1;
inline constexpr std::size_t kMaximumTransactionSize = 1U << 20U;
inline constexpr std::uint64_t kMaximumTransactionElements = 100'000ULL;
inline constexpr std::size_t kMaximumScriptSize = 100'000U;

struct TransactionInput {
    Hash256 previous_transaction_id{};
    std::uint32_t previous_output_index{0};
    std::vector<std::uint8_t> unlocking_script;
    std::uint32_t sequence{0xFFFFFFFFU};
};

struct TransactionOutput {
    std::uint64_t value{0};
    std::vector<std::uint8_t> locking_script;
};

struct Transaction {
    std::uint32_t version{kTransactionVersion};
    std::vector<TransactionInput> inputs;
    std::vector<TransactionOutput> outputs;
    std::uint32_t lock_time{0};
};

enum class TransactionError {
    none,
    unsupported_version,
    empty_inputs,
    empty_outputs,
    too_many_elements,
    script_too_large,
    transaction_too_large,
    malformed_encoding,
    non_canonical_integer,
    trailing_data,
    hash_unavailable
};

// Canonical wire format: version (u32 LE), CompactSize input count, inputs,
// CompactSize output count, outputs, lock_time (u32 LE). All integers are LE.
// CompactSize encodings must use their shortest representation.
[[nodiscard]] std::optional<std::vector<std::uint8_t>>
encode_transaction(const Transaction& transaction);

[[nodiscard]] std::optional<Transaction>
decode_transaction(std::span<const std::uint8_t> bytes,
                   TransactionError* error = nullptr);

// Transaction ID is SHA256(SHA256(canonical_serialization)); the returned
// 32 bytes are the raw digest bytes, not a reversed display string.
[[nodiscard]] std::optional<Hash256>
compute_transaction_id(const Transaction& transaction);

// SHA256d over arbitrary bytes, returning the raw 32-byte digest.
[[nodiscard]] std::optional<Hash256>
compute_sha256d(std::span<const std::uint8_t> bytes);

} // namespace arvion::chain