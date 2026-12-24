#include "arvion/chain/transaction.hpp"

#include <array>
#include <cassert>
#include <cstdint>
#include <iostream>

int main() {
    using namespace arvion::chain;

    Transaction tx;
    tx.version = kTransactionVersion;
    tx.lock_time = 42;

    TransactionInput input;
    input.previous_transaction_id[0] = 0x11;
    input.previous_output_index = 7;
    input.unlocking_script = {0x51, 0x21, 0x02};
    input.sequence = 0xFFFFFFFEU;
    tx.inputs.push_back(input);

    TransactionOutput output;
    output.value = 123'456'789ULL;
    output.locking_script = {0x76, 0xA9, 0x14, 0x88, 0xAC};
    tx.outputs.push_back(output);

    const auto encoded = encode_transaction(tx);
    assert(encoded.has_value());
    assert(encoded->size() == 4 + 1 + 32 + 4 + 1 + 3 + 4 + 1 + 8 + 1 + 5 + 4);
    assert((*encoded)[0] == 1 && (*encoded)[1] == 0);
    assert((*encoded)[4] == 1); // one input
    assert((*encoded)[5] == 0x11);
    assert((*encoded)[37] == 7); // previous output index, little-endian

    TransactionError error = TransactionError::none;
    const auto decoded = decode_transaction(*encoded, &error);
    assert(decoded.has_value());
    assert(error == TransactionError::none);
    assert(decoded->version == tx.version);
    assert(decoded->inputs.size() == 1);
    assert(decoded->inputs[0].previous_transaction_id == input.previous_transaction_id);
    assert(decoded->inputs[0].previous_output_index == input.previous_output_index);
    assert(decoded->inputs[0].unlocking_script == input.unlocking_script);
    assert(decoded->inputs[0].sequence == input.sequence);
    assert(decoded->outputs.size() == 1);
    assert(decoded->outputs[0].value == output.value);
    assert(decoded->outputs[0].locking_script == output.locking_script);
    assert(decoded->lock_time == tx.lock_time);

    const auto txid = compute_transaction_id(tx);
    assert(txid.has_value());
    const Hash256 expected_txid{
        0xAC, 0x0D, 0x42, 0x67, 0x29, 0xAE, 0xC0, 0x4B,
        0xE7, 0x5A, 0x5F, 0xF3, 0x5C, 0xB6, 0x18, 0x8A,
        0x1B, 0x54, 0x4F, 0xEA, 0x11, 0x42, 0xD0, 0x7B,
        0x59, 0xD0, 0x58, 0x8C, 0x93, 0x8E, 0x39, 0xFA
    };
    assert(*txid == expected_txid);
    const auto txid_again = compute_transaction_id(*decoded);
    assert(txid_again.has_value());
    assert(*txid == *txid_again);

    auto trailing = *encoded;
    trailing.push_back(0);
    assert(!decode_transaction(trailing, &error));
    assert(error == TransactionError::trailing_data);

    auto noncanonical = *encoded;
    noncanonical[4] = 253;
    noncanonical.insert(noncanonical.begin() + 5, {1, 0});
    assert(!decode_transaction(noncanonical, &error));
    assert(error == TransactionError::non_canonical_integer);

    auto unsupported = tx;
    unsupported.version = 2;
    assert(!encode_transaction(unsupported));

    Transaction empty;
    assert(!encode_transaction(empty));

    std::cout << "ARVION transaction tests passed\n";
}