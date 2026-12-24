#include "arvion/consensus/monetary.hpp"

#include <cassert>
#include <cstdint>
#include <iostream>
#include <limits>

int main() {
    using namespace arvion::consensus;

    assert(kAtomicUnitsPerArv == 100'000'000ULL);
    assert(kMaximumSupply == 2'100'000'000'000'000ULL);
    assert(kProposedFounderAllocation == 210'000'000'000'000ULL);
    assert(kMaximumMiningAllocation == 1'890'000'000'000'000ULL);

    // Genesis height zero is the separate founder allocation. Mining begins
    // at height one and each mining era contains exactly 210,000 blocks.
    assert(block_subsidy(0) == 0);
    assert(block_subsidy(1) == 4'500'000'000ULL);
    assert(block_subsidy(kHalvingInterval) == 4'500'000'000ULL);
    assert(block_subsidy(kHalvingInterval + 1) == 2'250'000'000ULL);
    assert(block_subsidy(2 * kHalvingInterval + 1) == 1'125'000'000ULL);

    assert(mining_subsidy_for_blocks(0) == 0);
    assert(mining_subsidy_for_blocks(1) == 4'500'000'000ULL);
    assert(mining_subsidy_for_blocks(kHalvingInterval) ==
           945'000'000'000'000ULL);
    assert(mining_subsidy_for_blocks(kHalvingInterval + 1) ==
           945'002'250'000'000ULL);

    // With integer atomic units and round-down halving, the final nonzero
    // era pays one atomic unit per block. The next era has zero subsidy.
    constexpr std::uint64_t final_nonzero_era = 32;
    constexpr std::uint64_t first_zero_era = 33;
    assert(block_subsidy(final_nonzero_era * kHalvingInterval + 1) == 1);
    assert(block_subsidy(first_zero_era * kHalvingInterval + 1) == 0);

    // Flooring each halving leaves 2,100,000 atomic units (0.021 ARV)
    // unissued. The maximum supply is a cap, not a promise all units issue.
    constexpr Amount expected_mining_issuance = 1'889'999'997'900'000ULL;
    assert(mining_subsidy_for_blocks(std::numeric_limits<std::uint64_t>::max()) ==
           expected_mining_issuance);
    assert(expected_mining_issuance < kMaximumMiningAllocation);
    assert(kMaximumMiningAllocation - expected_mining_issuance == 2'100'000ULL);

    assert(proposed_supply_after_blocks(0) == kProposedFounderAllocation);
    assert(proposed_supply_after_blocks(std::numeric_limits<std::uint64_t>::max()) ==
           kProposedFounderAllocation + expected_mining_issuance);
    assert(proposed_supply_after_blocks(std::numeric_limits<std::uint64_t>::max()) <=
           kMaximumSupply);

    std::cout << "ARVION monetary rules tests passed\n";
}
