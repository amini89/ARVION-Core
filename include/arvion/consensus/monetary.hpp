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

// Returns the proposed subsidy for a zero-based block height.
// Integer division rounds each halving down to the smallest ARV unit.
// This is a draft monetary rule, not yet wired into block validation.
[[nodiscard]] Amount block_subsidy(std::uint64_t height) noexcept;

// Returns the sum of subsidies for block heights [0, block_count).
// The result is bounded by the proposed mining allocation.
[[nodiscard]] Amount mining_subsidy_for_blocks(std::uint64_t block_count) noexcept;

// Returns the proposed founder allocation plus scheduled mining issuance.
// This is an accounting helper; it does not create or distribute coins.
[[nodiscard]] Amount proposed_supply_after_blocks(std::uint64_t block_count) noexcept;

} // namespace arvion::consensus
