#include "arvion/chain/utxo.hpp"
#include "arvion/chain/authorization.hpp"
#include "arvion/chain/merkle.hpp"
#include "arvion/consensus/monetary.hpp"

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

void sign(Transaction& transaction, std::size_t input_index, const Coin& coin,
          const secp256k1_context* context,
          const std::array<std::uint8_t, 32>& secret) {
    const auto digest = compute_signature_hash(transaction, input_index, coin);
    assert(digest);
    secp256k1_ecdsa_signature signature{};
    assert(secp256k1_ecdsa_sign(context, &signature, digest->data(),
                                secret.data(), nullptr, nullptr) == 1);
    std::array<std::uint8_t, 64> compact{};
    assert(secp256k1_ecdsa_signature_serialize_compact(
        context, compact.data(), &signature) == 1);
    transaction.inputs[input_index].unlocking_script.assign(
        compact.begin(), compact.end());
}

Block make_block(const std::vector<std::uint8_t>& locking_script,
                 const Hash256& funding_id,
                 const secp256k1_context* context,
                 const std::array<std::uint8_t, 32>& secret) {
    constexpr std::uint64_t height = 200;
    const Coin funding_coin{10'000, locking_script, 1, false};

    Transaction first;
    first.inputs.push_back(TransactionInput{
        funding_id, 0, {}, std::numeric_limits<std::uint32_t>::max()});
    first.outputs.push_back(TransactionOutput{9'000, locking_script});
    sign(first, 0, funding_coin, context, secret);
    const auto first_id = compute_transaction_id(first);
    assert(first_id);

    const Coin first_output{9'000, locking_script, height, false};
    Transaction second;
    second.inputs.push_back(TransactionInput{
        *first_id, 0, {}, std::numeric_limits<std::uint32_t>::max()});
    second.outputs.push_back(TransactionOutput{8'000, locking_script});
    sign(second, 0, first_output, context, secret);

    Transaction coinbase;
    coinbase.inputs.push_back(TransactionInput{
        Hash256{}, std::numeric_limits<std::uint32_t>::max(),
        coinbase_height_commitment(height),
        std::numeric_limits<std::uint32_t>::max()});
    coinbase.outputs.push_back(TransactionOutput{
        arvion::consensus::block_subsidy(height) + 2'000, locking_script});

    Block block;
    block.header.version = kBlockHeaderVersion;
    block.header.height = height;
    block.header.timestamp = 1'800'000'000;
    block.header.previous_block_hash = filled(0xAA);
    block.transactions = {coinbase, first, second};

    std::array<Hash256, 3> txids{
        *compute_transaction_id(block.transactions[0]),
        *compute_transaction_id(block.transactions[1]),
        *compute_transaction_id(block.transactions[2])};
    const auto merkle = compute_merkle_root(txids);
    assert(merkle);
    block.header.merkle_root = merkle->root;
    return block;
}

void fund(UtxoSet& set, const Hash256& funding_id,
          const std::vector<std::uint8_t>& locking_script) {
    assert(set.add_coin(OutPoint{funding_id, 0},
                        Coin{10'000, locking_script, 1, false}));
}

} // namespace

int main() {
    auto* context = secp256k1_context_create(SECP256K1_CONTEXT_NONE);
    assert(context != nullptr);
    std::array<std::uint8_t, 32> secret{};
    secret.back() = 9;
    const auto locking_script = make_locking_script(context, secret);
    const Hash256 funding_id = filled(0x11);
    const Hash256 parent_hash = filled(0xAA);

    UtxoSet set;
    fund(set, funding_id, locking_script);
    const Block block = make_block(locking_script, funding_id, context, secret);

    assert(validate_block_merkle(block) == BlockError::none);
    assert(validate_block_coinbase(block) == BlockError::none);
    assert(validate_coinbase_reward(block, 2'000) == BlockError::none);

    BlockUndo undo;
    UtxoError utxo_error = UtxoError::none;
    const auto status = set.connect_block(
        block, 200, parent_hash, undo, &utxo_error);
    assert(status == BlockError::none);
    assert(utxo_error == UtxoError::none);
    assert(undo.is_valid());
    assert(set.find(OutPoint{funding_id, 0}) == nullptr);

    const auto coinbase_id = compute_transaction_id(block.transactions.front());
    const auto second_id = compute_transaction_id(block.transactions.back());
    assert(coinbase_id && second_id);
    const auto* coinbase_coin = set.find(OutPoint{*coinbase_id, 0});
    const auto* final_spend = set.find(OutPoint{*second_id, 0});
    assert(coinbase_coin != nullptr && coinbase_coin->coinbase);
    assert(final_spend != nullptr && final_spend->value == 8'000);
    assert(set.size() == 2);

    // Block undo is bound to the originating UTXO set.
    BlockUndo copied_undo = undo;
    UtxoSet other_set;
    fund(other_set, funding_id, locking_script);
    const auto other_size = other_set.size();
    assert(!other_set.disconnect_block(copied_undo, &utxo_error));
    assert(utxo_error == UtxoError::invalid_undo);
    assert(other_set.size() == other_size);

    // A block cannot be disconnected before a later state mutation/block.
    assert(set.disconnect_block(undo, &utxo_error));
    assert(!undo.is_valid());
    assert(set.size() == 1);
    assert(set.find(OutPoint{funding_id, 0}) != nullptr);
    assert(!set.disconnect_block(copied_undo, &utxo_error));
    assert(utxo_error == UtxoError::invalid_undo);

    // Parent/height mismatch is rejected without changing the state.
    BlockUndo bad_parent_undo;
    assert(set.connect_block(block, 201, parent_hash,
                             bad_parent_undo, &utxo_error) ==
           BlockError::chain_link_mismatch);
    assert(set.size() == 1);

    // An overpaying coinbase fails after staged transaction processing, but
    // the live UTXO set remains exactly as it was before the attempted block.
    Block overpay = block;
    ++overpay.transactions.front().outputs.front().value;
    std::array<Hash256, 3> overpay_ids{
        *compute_transaction_id(overpay.transactions[0]),
        *compute_transaction_id(overpay.transactions[1]),
        *compute_transaction_id(overpay.transactions[2])};
    const auto overpay_merkle = compute_merkle_root(overpay_ids);
    assert(overpay_merkle);
    overpay.header.merkle_root = overpay_merkle->root;
    BlockUndo overpay_undo;
    assert(set.connect_block(overpay, 200, parent_hash,
                             overpay_undo, &utxo_error) ==
           BlockError::coinbase_reward_exceeded);
    assert(set.size() == 1);
    assert(set.find(OutPoint{funding_id, 0}) != nullptr);

    // Invalid authorization on a later same-block spend cannot partially
    // consume the funding coin or leave an earlier transaction applied.
    Block bad_signature = block;
    bad_signature.transactions[2].inputs[0].unlocking_script[0] ^= 0x01;
    std::array<Hash256, 3> bad_ids{
        *compute_transaction_id(bad_signature.transactions[0]),
        *compute_transaction_id(bad_signature.transactions[1]),
        *compute_transaction_id(bad_signature.transactions[2])};
    const auto bad_merkle = compute_merkle_root(bad_ids);
    assert(bad_merkle);
    bad_signature.header.merkle_root = bad_merkle->root;
    BlockUndo bad_signature_undo;
    assert(set.connect_block(bad_signature, 200, parent_hash,
                             bad_signature_undo, &utxo_error) ==
           BlockError::transaction_validation_failed);
    assert(utxo_error == UtxoError::authorization_failed);
    assert(set.size() == 1);
    assert(set.find(OutPoint{funding_id, 0}) != nullptr);

    // Same-block attempts to spend newly-created coinbase outputs are rejected
    // by the 100-block maturity rule.
    Block immature_spend = block;
    const auto immature_coinbase_id =
        compute_transaction_id(immature_spend.transactions.front());
    assert(immature_coinbase_id);
    Transaction spend_coinbase;
    spend_coinbase.inputs.push_back(TransactionInput{
        *immature_coinbase_id, 0, {}, std::numeric_limits<std::uint32_t>::max()});
    spend_coinbase.outputs.push_back(TransactionOutput{1, locking_script});
    const Coin immature_coin{arvion::consensus::block_subsidy(200) + 2'000,
                              locking_script, 200, true};
    sign(spend_coinbase, 0, immature_coin, context, secret);
    immature_spend.transactions.push_back(spend_coinbase);
    std::array<Hash256, 4> immature_ids{
        *compute_transaction_id(immature_spend.transactions[0]),
        *compute_transaction_id(immature_spend.transactions[1]),
        *compute_transaction_id(immature_spend.transactions[2]),
        *compute_transaction_id(immature_spend.transactions[3])};
    const auto immature_merkle = compute_merkle_root(immature_ids);
    assert(immature_merkle);
    immature_spend.header.merkle_root = immature_merkle->root;
    BlockUndo immature_undo;
    assert(set.connect_block(immature_spend, 200, parent_hash,
                             immature_undo, &utxo_error) ==
           BlockError::transaction_validation_failed);
    assert(utxo_error == UtxoError::immature_coinbase);
    assert(set.size() == 1);

    secp256k1_context_destroy(context);
    std::cout << "ARVION atomic block connection tests passed\n";
}
