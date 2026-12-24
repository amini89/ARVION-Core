#include "arvion/chain/block.hpp"
#include "arvion/chain/authorization.hpp"
#include "arvion/chain/merkle.hpp"

#include <secp256k1.h>

#include <array>
#include <cassert>
#include <cstdint>
#include <iostream>
#include <limits>
#include <vector>

using namespace arvion::chain;

namespace {

Hash256 filled(std::uint8_t value) {
    Hash256 hash{};
    hash.fill(value);
    return hash;
}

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

Block make_valid_block(const std::vector<std::uint8_t>& locking_script) {
    Block block;
    block.header.version = kBlockHeaderVersion;
    block.header.height = 1;
    block.header.timestamp = 1;
    block.header.previous_block_hash = filled(0xAA);

    Transaction coinbase;
    coinbase.inputs.push_back(TransactionInput{
        Hash256{}, std::numeric_limits<std::uint32_t>::max(),
        coinbase_height_commitment(1),
        std::numeric_limits<std::uint32_t>::max()});
    coinbase.outputs.push_back(TransactionOutput{
        45ULL * 100'000'000ULL + 500ULL, locking_script});

    Transaction regular;
    regular.inputs.push_back(TransactionInput{
        filled(0x22), 0, {0x01}, std::numeric_limits<std::uint32_t>::max()});
    regular.outputs.push_back(TransactionOutput{1'000, locking_script});

    block.transactions = {coinbase, regular};
    std::array<Hash256, 2> txids{
        *compute_transaction_id(block.transactions[0]),
        *compute_transaction_id(block.transactions[1])};
    const auto merkle = compute_merkle_root(txids);
    assert(merkle);
    block.header.merkle_root = merkle->root;
    return block;
}

} // namespace

int main() {
    auto* context = secp256k1_context_create(SECP256K1_CONTEXT_NONE);
    assert(context != nullptr);
    std::array<std::uint8_t, 32> secret{};
    secret.back() = 1;
    const auto locking_script = make_locking_script(context, secret);

    const auto commitment = coinbase_height_commitment(1);
    assert(commitment.size() == 8);
    assert(commitment[0] == 1);
    for (std::size_t i = 1; i < commitment.size(); ++i) assert(commitment[i] == 0);

    Block block = make_valid_block(locking_script);
    assert(is_coinbase_transaction(block.transactions.front()));
    assert(validate_block_coinbase(block) == BlockError::none);
    assert(validate_coinbase_reward(block, 500) == BlockError::none);
    assert(validate_block_merkle(block) == BlockError::none);

    // Coinbase cannot claim more than subsidy plus independently validated fees.
    auto overpay = block;
    ++overpay.transactions.front().outputs.front().value;
    assert(validate_coinbase_reward(overpay, 500) ==
           BlockError::coinbase_reward_exceeded);

    // A block without a coinbase is invalid; a coinbase later in the body is misplaced.
    auto no_coinbase = block;
    no_coinbase.transactions.erase(no_coinbase.transactions.begin());
    assert(validate_block_coinbase(no_coinbase) == BlockError::invalid_coinbase);

    auto misplaced = block;
    std::swap(misplaced.transactions[0], misplaced.transactions[1]);
    assert(validate_block_coinbase(misplaced) == BlockError::coinbase_not_first);

    // Coinbase height commitment and sequence are consensus fields.
    auto wrong_height = block;
    wrong_height.transactions.front().inputs.front().unlocking_script =
        coinbase_height_commitment(2);
    assert(validate_block_coinbase(wrong_height) ==
           BlockError::coinbase_height_mismatch);

    auto wrong_sequence = block;
    wrong_sequence.transactions.front().inputs.front().sequence = 0;
    assert(validate_block_coinbase(wrong_sequence) ==
           BlockError::coinbase_height_mismatch);

    // Normal transactions may not use the coinbase null-prevout encoding.
    auto null_spend = block;
    null_spend.transactions[1].inputs[0].previous_transaction_id = Hash256{};
    null_spend.transactions[1].inputs[0].previous_output_index =
        std::numeric_limits<std::uint32_t>::max();
    assert(validate_block_coinbase(null_spend) ==
           BlockError::null_prevout_in_regular_transaction);

    // Coinbase outputs must use the currently specified v1 locking template.
    auto bad_script = block;
    bad_script.transactions.front().outputs.front().locking_script = {0x51};
    assert(validate_block_coinbase(bad_script) == BlockError::invalid_coinbase);

    // Multiple inputs do not qualify as a coinbase transaction.
    auto multiple_inputs = block;
    multiple_inputs.transactions.front().inputs.push_back(
        TransactionInput{filled(0x33), 0, {}, 0xFFFFFFFFU});
    assert(validate_block_coinbase(multiple_inputs) == BlockError::invalid_coinbase);

    assert(validate_coinbase_reward(block, kMaximumMoney) == BlockError::money_range);

    secp256k1_context_destroy(context);
    std::cout << "ARVION coinbase rules tests passed\n";
}
