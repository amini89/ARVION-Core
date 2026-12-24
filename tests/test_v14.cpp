#include "arvion/chain/merkle.hpp"

#include <array>
#include <cassert>
#include <cstdint>
#include <iostream>
#include <vector>

int main() {
    using namespace arvion::chain;

    assert(!compute_merkle_root(std::span<const Hash256>{}));

    Hash256 one{};
    one.fill(0xA5);
    const std::array<Hash256, 1> single{one};
    const auto single_root = compute_merkle_root(single);
    assert(single_root && *single_root == one);

    Hash256 zero{};
    Hash256 ones{}; ones.fill(0x01);
    Hash256 twos{}; twos.fill(0x02);
    const std::array<Hash256, 3> leaves{zero, ones, twos};
    const auto root = compute_merkle_root(leaves);
    assert(root.has_value());

    const Hash256 expected{
        0xD6,0x38,0x46,0x40,0x76,0x2F,0x79,0x7E,
        0xDE,0x7E,0x7F,0x13,0x83,0x92,0x22,0xF9,
        0x45,0x22,0x72,0x80,0x99,0x32,0xCC,0x60,
        0x89,0xF7,0x01,0x33,0x1D,0xF4,0x55,0x2D
    };
    assert(*root == expected);

    const std::array<Hash256, 2> first_pair{zero, ones};
    const auto pair_root = compute_merkle_root(first_pair);
    const std::array<Hash256, 2> repeated_last{twos, twos};
    const auto duplicate_root = compute_merkle_root(repeated_last);
    assert(pair_root && duplicate_root);

    std::cout << "ARVION Merkle tree tests passed\n";
}
