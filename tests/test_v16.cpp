#include "arvion/chain/authorization.hpp"

#include <secp256k1.h>

#include <array>
#include <algorithm>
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
    const Hash256 expected_digest{
        0x85, 0x79, 0x2C, 0x1D, 0xA1, 0xCB, 0x5B, 0xE4,
        0x7E, 0x53, 0xF9, 0x73, 0xF6, 0xD6, 0xC5, 0x68,
        0xDC, 0xAE, 0x4D, 0x97, 0xE9, 0x3C, 0x7D, 0xB3,
        0x3B, 0x09, 0xAA, 0x9D, 0x26, 0x47, 0x44, 0x62
    };
    assert(*digest == expected_digest);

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

    auto changed_sequence = tx;
    changed_sequence.inputs[0].sequence ^= 1U;
    assert(!verify_input_authorization(changed_sequence, 0, spent_coin, &error));
    assert(error == AuthorizationError::invalid_signature);

    auto changed_lock_time = tx;
    ++changed_lock_time.lock_time;
    assert(!verify_input_authorization(changed_lock_time, 0, spent_coin, &error));
    assert(error == AuthorizationError::invalid_signature);

    auto wrong_coin = spent_coin;
    wrong_coin.value -= 1;
    assert(!verify_input_authorization(tx, 0, wrong_coin, &error));
    assert(error == AuthorizationError::invalid_signature);

    // Construct the mathematically equivalent high-S form and require rejection.
    auto high_s_tx = tx;
    std::array<std::uint8_t, 64> high_s{};
    std::copy(compact_signature.begin(), compact_signature.end(), high_s.begin());
    constexpr std::array<std::uint8_t, 32> curve_order{
        0xFF,0xFF,0xFF,0xFF,0xFF,0xFF,0xFF,0xFF,
        0xFF,0xFF,0xFF,0xFF,0xFF,0xFF,0xFF,0xFE,
        0xBA,0xAE,0xDC,0xE6,0xAF,0x48,0xA0,0x3B,
        0xBF,0xD2,0x5E,0x8C,0xD0,0x36,0x41,0x41
    };
    int borrow = 0;
    for (int i = 31; i >= 0; --i) {
        const auto offset = 32U + static_cast<std::size_t>(i);
        const int value = static_cast<int>(curve_order[static_cast<std::size_t>(i)]) -
                          static_cast<int>(compact_signature[offset]) - borrow;
        high_s[offset] = static_cast<std::uint8_t>(value & 0xFF);
        borrow = value < 0 ? 1 : 0;
    }
    high_s_tx.inputs[0].unlocking_script.assign(high_s.begin(), high_s.end());
    assert(!verify_input_authorization(high_s_tx, 0, spent_coin, &error));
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
