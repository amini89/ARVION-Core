#include "arvion/consensus/monetary.hpp"

#include <algorithm>

namespace arvion::consensus {

Amount block_subsidy(std::uint64_t height) noexcept {
    if (height == 0) return 0; // Genesis carries the separate founder allocation.
    const auto halvings = (height - 1) / kHalvingInterval;
    if (halvings >= 64) return 0;
    return kInitialBlockSubsidy >> halvings;
}

Amount mining_subsidy_for_blocks(std::uint64_t block_count) noexcept {
    Amount total = 0;
    std::uint64_t remaining = block_count;

    for (std::uint64_t era = 0; remaining > 0 && era < 64; ++era) {
        const Amount subsidy = era >= 64 ? 0 : (kInitialBlockSubsidy >> era);
        if (subsidy == 0) break;

        const auto blocks_in_era = std::min(remaining, kHalvingInterval);
        total += subsidy * blocks_in_era;
        remaining -= blocks_in_era;
    }

    return std::min(total, kMaximumMiningAllocation);
}

Amount proposed_supply_after_blocks(std::uint64_t block_count) noexcept {
    return kProposedFounderAllocation + mining_subsidy_for_blocks(block_count);
}

} // namespace arvion::consensus
