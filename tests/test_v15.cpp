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
    assert(!set.add_coin(funding, Coin{1, {0x51}, 1, false}));
    assert(!set.add_coin(OutPoint{funding_id, 1}, Coin{kMaximumMoney + 1, {0x51}, 1, false}));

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
    assert(!undo.is_valid());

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

    // Missing inputs are rejected without changing the set.
    Transaction missing;
    Hash256 missing_id{}; missing_id.fill(0x33);
    missing.inputs.push_back(TransactionInput{missing_id, 0, {}, 0xFFFFFFFFU});
    missing.outputs.push_back(TransactionOutput{1, {0x51}});
    TransactionUndo missing_undo;
    assert(!set.apply_transaction_accounting_only(missing, 200, missing_undo, &error));
    assert(error == UtxoError::missing_input && set.size() == 1);

    // Input sums above the monetary cap are rejected without consuming coins.
    Hash256 large_id{}; large_id.fill(0x44);
    Hash256 extra_id{}; extra_id.fill(0x55);
    assert(set.add_coin(OutPoint{large_id, 0}, Coin{kMaximumMoney, {0x51}, 1, false}));
    assert(set.add_coin(OutPoint{extra_id, 0}, Coin{1, {0x51}, 1, false}));
    Transaction overflow;
    overflow.inputs.push_back(TransactionInput{large_id, 0, {}, 0xFFFFFFFFU});
    overflow.inputs.push_back(TransactionInput{extra_id, 0, {}, 0xFFFFFFFFU});
    overflow.outputs.push_back(TransactionOutput{1, {0x51}});
    TransactionUndo overflow_undo;
    assert(!set.apply_transaction_accounting_only(overflow, 200, overflow_undo, &error));
    assert(error == UtxoError::money_range);
    assert(set.find(OutPoint{large_id, 0}) != nullptr);
    assert(set.find(OutPoint{extra_id, 0}) != nullptr);

    // Output sums above the monetary cap are rejected without consuming inputs.
    Transaction output_overflow;
    output_overflow.inputs.push_back(TransactionInput{large_id, 0, {}, 0xFFFFFFFFU});
    output_overflow.outputs.push_back(TransactionOutput{kMaximumMoney, {0x51}});
    output_overflow.outputs.push_back(TransactionOutput{1, {0x51}});
    TransactionUndo output_overflow_undo;
    assert(!set.apply_transaction_accounting_only(output_overflow, 200,
                                                   output_overflow_undo, &error));
    assert(error == UtxoError::money_range);
    assert(set.find(OutPoint{large_id, 0}) != nullptr);

    // Coinbase maturity is enforced at the exact 100-block boundary.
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

    Transaction mature;
    mature.inputs.push_back(TransactionInput{coinbase_id, 0, {}, 0xFFFFFFFFU});
    mature.outputs.push_back(TransactionOutput{4'000, {0x51}});
    TransactionUndo mature_undo;
    const auto mature_fee = set.apply_transaction_accounting_only(
        mature, 250, mature_undo, &error);
    assert(mature_fee && *mature_fee == 1'000);
    assert(set.disconnect_transaction(mature_undo, &error));
    assert(set.find(coinbase) != nullptr);

    // An empty undo record must never mutate the set.
    TransactionUndo invalid_undo;
    const auto size_before_invalid_undo = set.size();
    assert(!set.disconnect_transaction(invalid_undo, &error));
    assert(error == UtxoError::invalid_undo);
    assert(set.size() == size_before_invalid_undo);

    std::cout << "ARVION UTXO accounting tests passed\n";
}
