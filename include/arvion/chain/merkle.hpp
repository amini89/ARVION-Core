#pragma once

#include "arvion/chain/block_header.hpp"

#include <optional>
#include <span>
#include <vector>

namespace arvion::chain {

// Computes the Bitcoin-style Merkle root over raw 32-byte transaction IDs.
// Odd-width levels duplicate their final hash. Empty input is invalid.
[[nodiscard]] std::optional<Hash256>
compute_merkle_root(std::span<const Hash256> transaction_ids);

} // namespace arvion::chain
