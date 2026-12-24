#include "arvion/chain/authorization.hpp"

#include <secp256k1.h>

#include <array>
#include <cassert>
#include <cstdint>
#include <iostream>
#include <vector>

int main() {
    using namespace arvion::chain;

    auto* context = secp256k1_context_create(SECP256K1_CONTEXT_NONE);
    assert(context != nullptr);

    std::array<std::uint8_t, 32> secret{};
    secret.back() = 1;
    secp256k1_pubkey public_key{};
    assert(secp256k1_ec_pubkey_create(context, &public_key, secret.data()) == 1);

    std::array<std::uint8_t, 33> serialized_key{};
    std::size_t serialized_key_size = serialized_key.size();
    assert(secp256k1_ec_pubkey_serialize(context, serialized_key.data(),
        &serialized_key_size, &public_key, SECP256K1_EC_COMPRESSED) == 1);
    assert(serialized_key_size == serialized_key.size());

    Coin spent_coin;
    spent_coin.value = 10'000;
    spent_coin.locking_script.push_back(0x01);
    spent_coin.locking_script.insert(spent_coin.locking_script.end(),
                                     serialized_key.begin(), serialized_key.end());
    spent_coin.height = 1;
    spent_coin.coinbase = false;

    Transaction tx;
    tx.inputs.push_back(TransactionInput{});
    tx.inputs[0].previous_transaction_id.fill(0x42);
    tx.inputs[0].previous_output_index = 3;
    tx.inputs[0].sequence = 0xFFFFFFFEU;
    tx.outputs.push_back(TransactionOutput{9'000, {0x01, 0x51}});
    tx.lock_time = 17;

    AuthorizationError error = AuthorizationError::none;
    const auto digest = compute_signature_hash(tx, 0, spent_coin, &error);
    assert(digest && error == AuthorizationError::none);

    secp256k1_ecdsa_signature signature{};
    assert(secp256k1_ecdsa_sign(context, &signature, digest->data(),
                                secret.data(), nullptr, nullptr) == 1);
    std::array<std::uint8_t, 64> compact_signature{};
    assert(secp256k1_ecdsa_signature_serialize_compact(
        context, compact_signature.data(), &signature) == 1);
    tx.inputs[0].unlocking_script.assign(compact_signature.begin(),
                                         compact_signature.end());

    assert(verify_input_authorization(tx, 0, spent_coin, &error));
    assert(error == AuthorizationError::none);

    // Unlocking data is excluded from the signature preimage.
    const auto digest_before = compute_signature_hash(tx, 0, spent_coin);
    tx.inputs[0].unlocking_script[0] ^= 0x01;
    const auto digest_after = compute_signature_hash(tx, 0, spent_coin);
    assert(digest_before && digest_after && *digest_before == *digest_after);
    tx.inputs[0].unlocking_script[0] ^= 0x01;
    assert(verify_input_authorization(tx, 0, spent_coin));

    // Every committed transaction field invalidates the original signature.
    tx.outputs[0].value -= 1;
    assert(!verify_input_authorization(tx, 0, spent_coin, &error));
    assert(error == AuthorizationError::invalid_signature);
    tx.outputs[0].value += 1;

    auto wrong_coin = spent_coin;
    wrong_coin.value -= 1;
    assert(!verify_input_authorization(tx, 0, wrong_coin, &error));
    assert(error == AuthorizationError::invalid_signature);

    auto invalid_signature_tx = tx;
    invalid_signature_tx.inputs[0].unlocking_script.assign(64, 0);
    assert(!verify_input_authorization(invalid_signature_tx, 0, spent_coin, &error));
    assert(error == AuthorizationError::invalid_signature);

    auto invalid_key_coin = spent_coin;
    invalid_key_coin.locking_script[1] = 0x04; // uncompressed prefix in a 33-byte slot
    assert(!verify_input_authorization(tx, 0, invalid_key_coin, &error));
    assert(error == AuthorizationError::invalid_public_key);

    auto unsupported_coin = spent_coin;
    unsupported_coin.locking_script[0] = 0x02;
    assert(!compute_signature_hash(tx, 0, unsupported_coin, &error));
    assert(error == AuthorizationError::unsupported_locking_script);

    assert(!compute_signature_hash(tx, 1, spent_coin, &error));
    assert(error == AuthorizationError::input_index_out_of_range);

    secp256k1_context_destroy(context);
    std::cout << "ARVION authorization tests passed\n";
}
