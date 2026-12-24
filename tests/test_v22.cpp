#include "arvion/chain/block.hpp"
#include "arvion/chain/utxo.hpp"
#include "arvion/chain/merkle.hpp"
#include "arvion/consensus/monetary.hpp"

#include <secp256k1.h>

#include <array>
#include <cassert>
#include <cstdint>
#include <iostream>
#include <vector>

using namespace arvion::chain;

namespace {

std::vector<std::uint8_t> make_locking_script(
    const secp256k1_context* context,
    const std::array<std::uint8_t, 32>& secret) {
    secp256k1_pubkey public_key{};
    assert(secp256k1_ec_pubkey_create(context, &public_key, secret.data()) == 1);
    std::array<std::uint8_t, 33> serialized{};
    std::size_t length = serialized.size();
    assert(secp256k1_ec_pubkey_serialize(
        context, serialized.data(), &length, &public_key,
        SECP256K1_EC_COMPRESSED) == 1);
    assert(length == serialized.size());
    std::vector<std::uint8_t> script{0x01};
    script.insert(script.end(), serialized.begin(), serialized.end());
    return script;
}

} // namespace

int main() {
    using namespace arvion::consensus;

    auto* context = secp256k1_context_create(SECP256K1_CONTEXT_NONE);
    assert(context != nullptr);
    std::array<std::uint8_t, 32> secret{};
    secret.back() = 0x42;
    const auto founder_script = make_locking_script(context, secret);

    BlockError block_error = BlockError::none;
    const auto genesis = make_genesis_block(founder_script, 1'800'000'000, 0,
                                            &block_error);
    assert(genesis && block_error == BlockError::none);
    assert(genesis->header.height == 0);
    assert(is_zero_hash(genesis->header.previous_block_hash));
    assert(genesis->transactions.size() == 1);
    assert(is_coinbase_transaction(genesis->transactions.front()));
    assert(genesis->transactions.front().outputs.front().value ==
           kProposedFounderAllocation);
    assert(validate_block_merkle(*genesis) == BlockError::none);
    assert(validate_block_coinbase(*genesis) == BlockError::none);
    assert(validate_coinbase_reward(*genesis, 0) == BlockError::none);

    const auto block_id_a = compute_block_id(genesis->header);
    const auto block_id_b = compute_block_id(genesis->header);
    assert(block_id_a && block_id_b && *block_id_a == *block_id_b);

    const auto encoded = encode_block(*genesis, &block_error);
    assert(encoded && block_error == BlockError::none);
    const auto decoded = decode_block(*encoded, &block_error);
    assert(decoded && validate_coinbase_reward(*decoded, 0) == BlockError::none);

    // Genesis connects only to a completely fresh state.
    UtxoSet set;
    BlockUndo undo;
    UtxoError utxo_error = UtxoError::none;
    assert(set.connect_block(*genesis, 0, Hash256{}, undo, &utxo_error) ==
           BlockError::none);
    assert(undo.is_valid());
    const auto founder_txid = compute_transaction_id(genesis->transactions.front());
    assert(founder_txid);
    const auto* founder_coin = set.find(OutPoint{*founder_txid, 0});
    assert(founder_coin != nullptr);
    assert(founder_coin->value == kProposedFounderAllocation);
    assert(founder_coin->coinbase);
    assert(set.size() == 1);

    // The genesis block is immutable and cannot be disconnected.
    assert(!set.disconnect_block(undo, &utxo_error));
    assert(utxo_error == UtxoError::invalid_undo);
    assert(set.size() == 1);

    // A non-empty UTXO state cannot accept another genesis block.
    UtxoSet nonempty;
    Hash256 funding_id{};
    funding_id.fill(0x33);
    assert(nonempty.add_coin(OutPoint{funding_id, 0},
                             Coin{1, founder_script, 1, false}));
    BlockUndo rejected_undo;
    assert(nonempty.connect_block(*genesis, 0, Hash256{}, rejected_undo,
                                  &utxo_error) == BlockError::chain_link_mismatch);
    assert(nonempty.size() == 1);

    // Genesis allocation is exact: it is neither mining subsidy nor fees.
    Block wrong_allocation = *genesis;
    ++wrong_allocation.transactions.front().outputs.front().value;
    const auto wrong_txid = compute_transaction_id(
        wrong_allocation.transactions.front());
    assert(wrong_txid);
    const auto wrong_merkle = compute_merkle_root(
        std::span<const Hash256>(&*wrong_txid, 1));
    assert(wrong_merkle);
    wrong_allocation.header.merkle_root = wrong_merkle->root;
    assert(validate_coinbase_reward(wrong_allocation, 0) ==
           BlockError::invalid_genesis);

    assert(!make_genesis_block(founder_script, 0, 0, &block_error));
    assert(block_error == BlockError::invalid_genesis);
    const std::vector<std::uint8_t> invalid_script{0x51};
    assert(!make_genesis_block(invalid_script, 1'800'000'000, 0, &block_error));
    assert(block_error == BlockError::invalid_genesis);

    // Genesis has no mining subsidy; mining starts at height one.
    assert(block_subsidy(0) == 0);
    assert(block_subsidy(1) == kInitialBlockSubsidy);

    secp256k1_context_destroy(context);
    std::cout << "ARVION genesis block tests passed\n";
}
