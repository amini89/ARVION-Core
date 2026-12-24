#include "arvion/chain/utxo.hpp"

#include <array>
#include <cassert>
#include <cstdint>
#include <iostream>
#include <vector>

int main() {
    using namespace arvion::chain;

    UtxoSet set;
    Hash256 funding_id{}; funding_id.fill(0x11);
    const OutPoint funding{funding_id, 0};
    assert(set.add_coin(funding, Coin{10'000, {0x51}, 1, false}));

    Transaction spend;
    spend.inputs.push_back(TransactionInput{funding_id, 0, {0x01}, 0xFFFFFFFFU});
    spend.outputs.push_back(TransactionOutput{7'500, {0x51}});
    spend.outputs.push_back(TransactionOutput{2'000, {0x51}});

    TransactionUndo undo;
    UtxoError error = UtxoError::none;
    const auto fee = set.apply_transaction_accounting_only(spend, 200, undo, &error);
    assert(fee && *fee == 500 && error == UtxoError::none);
    assert(set.find(funding) == nullptr);
    assert(set.size() == 2);

    const auto txid = compute_transaction_id(spend);
    assert(txid);
    const OutPoint first_created{*txid, 0};
    assert(set.find(first_created) != nullptr);
    assert(set.find(first_created)->value == 7'500);

    // Undo must restore the spent coin and remove all created outputs.
    assert(set.disconnect_transaction(undo, &error));
    assert(set.size() == 1);
    assert(set.find(funding) != nullptr && set.find(funding)->value == 10'000);
    assert(!undo.valid);

    // Duplicate inputs are rejected without changing state.
    Transaction duplicate;
    duplicate.inputs.push_back(TransactionInput{funding_id, 0, {}, 0xFFFFFFFFU});
    duplicate.inputs.push_back(TransactionInput{funding_id, 0, {}, 0xFFFFFFFFU});
    duplicate.outputs.push_back(TransactionOutput{1, {0x51}});
    TransactionUndo duplicate_undo;
    assert(!set.apply_transaction_accounting_only(duplicate, 200,
                                                   duplicate_undo, &error));
    assert(error == UtxoError::duplicate_input && set.size() == 1);

    // Overspending is rejected without consuming the funding output.
    Transaction overspend;
    overspend.inputs.push_back(TransactionInput{funding_id, 0, {}, 0xFFFFFFFFU});
    overspend.outputs.push_back(TransactionOutput{10'001, {0x51}});
    TransactionUndo overspend_undo;
    assert(!set.apply_transaction_accounting_only(overspend, 200,
                                                   overspend_undo, &error));
    assert(error == UtxoError::insufficient_input_value && set.size() == 1);

    // Coinbase maturity is enforced by accounting state.
    Hash256 coinbase_id{}; coinbase_id.fill(0x22);
    const OutPoint coinbase{coinbase_id, 0};
    assert(set.add_coin(coinbase, Coin{5'000, {0x51}, 150, true}));
    Transaction immature;
    immature.inputs.push_back(TransactionInput{coinbase_id, 0, {}, 0xFFFFFFFFU});
    immature.outputs.push_back(TransactionOutput{4'000, {0x51}});
    TransactionUndo immature_undo;
    assert(!set.apply_transaction_accounting_only(immature, 249,
                                                   immature_undo, &error));
    assert(error == UtxoError::immature_coinbase);
    assert(set.find(coinbase) != nullptr);

    std::cout << "ARVION UTXO accounting tests passed\n";
}
