#pragma once

#include <cstdint>

namespace arvion::consensus {

using Amount = std::uint64_t;

inline constexpr Amount kAtomicUnitsPerArv = 100'000'000ULL;
inline constexpr Amount kMaximumSupply = 21'000'000ULL * kAtomicUnitsPerArv;
inline constexpr Amount kProposedFounderAllocation = 2'100'000ULL * kAtomicUnitsPerArv;
inline constexpr Amount kMaximumMiningAllocation = kMaximumSupply - kProposedFounderAllocation;
inline constexpr Amount kInitialBlockSubsidy = 45ULL * kAtomicUnitsPerArv;
inline constexpr std::uint64_t kHalvingInterval = 210'000ULL;

// Height zero is reserved for the founder-allocation genesis block and pays
// no mining subsidy. Mining begins at height one; each era contains 210,000
// non-genesis blocks. Halvings round down to atomic units.
[[nodiscard]] Amount block_subsidy(std::uint64_t height) noexcept;

// Returns the sum of the first block_count non-genesis mining subsidies.
// The result is bounded by the proposed mining allocation.
[[nodiscard]] Amount mining_subsidy_for_blocks(std::uint64_t block_count) noexcept;

// Returns the proposed founder allocation plus scheduled mining issuance.
// This is an accounting helper; it does not create or distribute coins.
[[nodiscard]] Amount proposed_supply_after_blocks(std::uint64_t block_count) noexcept;

} // namespace arvion::consensus
