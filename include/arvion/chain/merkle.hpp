#pragma once

#include "arvion/chain/block_header.hpp"

#include <cstddef>
#include <optional>
#include <span>
#include <vector>

namespace arvion::chain {

inline constexpr std::size_t kMaximumMerkleLeaves = 100'000;

struct MerkleResult {
    Hash256 root{};
    // True when an equal pair occurred in an existing level before odd-leaf
    // duplication. Consensus validation must reject mutated trees.
    bool mutated{false};
};

// Computes a deterministic SHA256d Merkle root over raw 32-byte transaction IDs.
// Odd-width levels duplicate their final hash. Empty/oversized input is invalid.
[[nodiscard]] std::optional<MerkleResult>
compute_merkle_root(std::span<const Hash256> transaction_ids);

} // namespace arvion::chain
