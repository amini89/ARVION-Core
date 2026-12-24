#include "arvion/chain/utxo.hpp"
#include "arvion/chain/authorization.hpp"

#include <secp256k1.h>

#include <array>
#include <cassert>
#include <cstdint>
#include <iostream>
#include <vector>

namespace {

using namespace arvion::chain;

std::vector<std::uint8_t> make_locking_script(
    const secp256k1_context* context, const std::array<std::uint8_t, 32>& secret) {
    secp256k1_pubkey public_key{};
    assert(secp256k1_ec_pubkey_create(context, &public_key, secret.data()) == 1);
    std::array<std::uint8_t, 33> serialized{};
    std::size_t size = serialized.size();
    assert(secp256k1_ec_pubkey_serialize(context, serialized.data(), &size,
        &public_key, SECP256K1_EC_COMPRESSED) == 1);
    assert(size == serialized.size());
    std::vector<std::uint8_t> script{0x01};
    script.insert(script.end(), serialized.begin(), serialized.end());
    return script;
}

void sign_input(const secp256k1_context* context, Transaction& tx,
                std::size_t index, const Coin& coin,
                const std::array<std::uint8_t, 32>& secret) {
    const auto digest = compute_signature_hash(tx, index, coin);
    assert(digest);
    secp256k1_ecdsa_signature signature{};
    assert(secp256k1_ecdsa_sign(context, &signature, digest->data(),
                                secret.data(), nullptr, nullptr) == 1);
    std::array<std::uint8_t, 64> compact{};
    assert(secp256k1_ecdsa_signature_serialize_compact(
        context, compact.data(), &signature) == 1);
    tx.inputs[index].unlocking_script.assign(compact.begin(), compact.end());
}

void add_funding(UtxoSet& set, const Hash256& id, const Coin& coin) {
    assert(set.add_coin(OutPoint{id, 0}, coin));
}

} // namespace

int main() {
    using namespace arvion::chain;

    auto* context = secp256k1_context_create(SECP256K1_CONTEXT_NONE);
    assert(context != nullptr);
    std::array<std::uint8_t, 32> secret{};
    secret.back() = 7;

    Coin first_coin{5'000, make_locking_script(context, secret), 1, false};
    Coin second_coin{6'000, first_coin.locking_script, 1, false};
    Hash256 first_id{}; first_id.fill(0x11);
    Hash256 second_id{}; second_id.fill(0x22);

    Transaction tx;
    tx.inputs.push_back(TransactionInput{first_id, 0, {}, 0xFFFFFFFEU});
    tx.inputs.push_back(TransactionInput{second_id, 0, {}, 0xFFFFFFFDU});
    tx.outputs.push_back(TransactionOutput{10'000, first_coin.locking_script});
    tx.lock_time = 9;
    sign_input(context, tx, 0, first_coin, secret);
    sign_input(context, tx, 1, second_coin, secret);

    UtxoSet valid_set;
    add_funding(valid_set, first_id, first_coin);
    add_funding(valid_set, second_id, second_coin);
    TransactionUndo undo;
    UtxoError error = UtxoError::none;
    const auto fee = valid_set.apply_transaction(tx, 200, undo, &error);
    assert(fee && *fee == 1'000);
    assert(error == UtxoError::none);
    assert(valid_set.size() == 1);
    assert(valid_set.disconnect_transaction(undo, &error));
    assert(valid_set.size() == 2);

    // A bad signature on the second input must not consume the first input.
    auto invalid_tx = tx;
    invalid_tx.inputs[1].unlocking_script[0] ^= 0x80;
    UtxoSet invalid_set;
    add_funding(invalid_set, first_id, first_coin);
    add_funding(invalid_set, second_id, second_coin);
    TransactionUndo invalid_undo;
    assert(!invalid_set.apply_transaction(invalid_tx, 200, invalid_undo, &error));
    assert(error == UtxoError::authorization_failed);
    assert(invalid_set.size() == 2 && !invalid_undo.is_valid());

    // An unsupported output template is rejected even with valid input signatures.
    auto bad_output_tx = tx;
    bad_output_tx.outputs[0].locking_script = {0x51};
    sign_input(context, bad_output_tx, 0, first_coin, secret);
    sign_input(context, bad_output_tx, 1, second_coin, secret);
    UtxoSet bad_output_set;
    add_funding(bad_output_set, first_id, first_coin);
    add_funding(bad_output_set, second_id, second_coin);
    TransactionUndo bad_output_undo;
    assert(!bad_output_set.apply_transaction(bad_output_tx, 200,
                                              bad_output_undo, &error));
    assert(error == UtxoError::authorization_failed);
    assert(bad_output_set.size() == 2 && !bad_output_undo.is_valid());

    // Missing and duplicate inputs are rejected before any state change.
    auto missing_tx = tx;
    missing_tx.inputs[1].previous_transaction_id.fill(0x33);
    UtxoSet missing_set;
    add_funding(missing_set, first_id, first_coin);
    add_funding(missing_set, second_id, second_coin);
    TransactionUndo missing_undo;
    assert(!missing_set.apply_transaction(missing_tx, 200, missing_undo, &error));
    assert(error == UtxoError::missing_input && missing_set.size() == 2);

    auto duplicate_tx = tx;
    duplicate_tx.inputs[1].previous_transaction_id = first_id;
    duplicate_tx.inputs[1].previous_output_index = 0;
    sign_input(context, duplicate_tx, 0, first_coin, secret);
    sign_input(context, duplicate_tx, 1, first_coin, secret);
    UtxoSet duplicate_set;
    add_funding(duplicate_set, first_id, first_coin);
    TransactionUndo duplicate_undo;
    assert(!duplicate_set.apply_transaction(duplicate_tx, 200,
                                              duplicate_undo, &error));
    assert(error == UtxoError::duplicate_input && duplicate_set.size() == 1);

    // Coinbase maturity remains enforced by the validated entry point.
    Coin immature_coin{5'000, first_coin.locking_script, 150, true};
    Transaction immature_tx;
    immature_tx.inputs.push_back(TransactionInput{first_id, 0, {}, 0xFFFFFFFFU});
    immature_tx.outputs.push_back(TransactionOutput{4'000, first_coin.locking_script});
    sign_input(context, immature_tx, 0, immature_coin, secret);
    UtxoSet immature_set;
    add_funding(immature_set, first_id, immature_coin);
    TransactionUndo immature_undo;
    assert(!immature_set.apply_transaction(immature_tx, 249,
                                            immature_undo, &error));
    assert(error == UtxoError::immature_coinbase && immature_set.size() == 1);

    secp256k1_context_destroy(context);
    std::cout << "ARVION validated UTXO transaction tests passed\n";
}
