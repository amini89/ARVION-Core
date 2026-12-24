#include "arvion/chain/utxo.hpp"

#include <cassert>
#include <cstdint>
#include <iostream>
#include <type_traits>
#include <vector>

using namespace arvion::chain;

template <typename T>
concept HasPublicUndoTransactionId = requires(T value) { value.transaction_id_; };

namespace {

Hash256 id(std::uint8_t value) {
    Hash256 result{};
    result.fill(value);
    return result;
}

Transaction spend(const Hash256& previous, std::uint32_t index,
                  std::uint64_t output_value, std::uint8_t script_tag) {
    Transaction tx;
    tx.inputs.push_back(TransactionInput{previous, index, {0x01}, 0xFFFFFFFFU});
    tx.outputs.push_back(TransactionOutput{output_value, {0x51, script_tag}});
    return tx;
}

void fund(UtxoSet& set, const Hash256& funding_id, std::uint64_t value = 10'000) {
    assert(set.add_coin(OutPoint{funding_id, 0},
                        Coin{value, {0x51}, 1, false}));
}

} // namespace

int main() {
    static_assert(!std::is_aggregate_v<TransactionUndo>,
                  "undo internals must not be caller-aggregate-initializable");
    static_assert(!HasPublicUndoTransactionId<TransactionUndo>,
                  "undo transaction identity must remain private");

    const Hash256 funding_id = id(0x10);
    UtxoSet set;
    fund(set, funding_id);

    // Applying a transaction records an opaque undo tied to this exact set.
    Transaction first = spend(funding_id, 0, 9'000, 0xA1);
    const auto first_id = compute_transaction_id(first);
    assert(first_id);

    TransactionUndo first_undo;
    UtxoError error = UtxoError::none;
    const auto first_fee = set.apply_transaction_accounting_only(
        first, 200, first_undo, &error);
    assert(first_fee && *first_fee == 1'000);
    assert(first_undo.is_valid());
    assert(!set.add_coin(OutPoint{funding_id, 0},
                         Coin{10'000, {0x51}, 1, false}));

    // Build a dependent spend. Undo must be consumed in reverse application order.
    Transaction second = spend(*first_id, 0, 8'000, 0xB2);
    TransactionUndo second_undo;
    const auto second_fee = set.apply_transaction_accounting_only(
        second, 201, second_undo, &error);
    assert(second_fee && *second_fee == 1'000);
    assert(set.size() == 1);
    assert(!set.add_coin(OutPoint{*first_id, 0},
                         Coin{9'000, {0x51}, 200, false}));

    // The txid remains reserved even though its output has been spent.
    TransactionUndo duplicate_undo;
    assert(!set.apply_transaction_accounting_only(
        first, 200, duplicate_undo, &error));
    assert(error == UtxoError::duplicate_transaction_id);
    assert(set.size() == 1);

    const auto state_before_bad_disconnect = set.size();
    assert(!set.disconnect_transaction(first_undo, &error));
    assert(error == UtxoError::invalid_undo);
    assert(set.size() == state_before_bad_disconnect);
    assert(first_undo.is_valid());

    assert(set.disconnect_transaction(second_undo, &error));
    assert(!second_undo.is_valid());
    assert(set.disconnect_transaction(first_undo, &error));
    assert(!first_undo.is_valid());
    assert(set.size() == 1);
    assert(set.find(OutPoint{funding_id, 0}) != nullptr);

    // A copied undo cannot be replayed after its original has been consumed.
    TransactionUndo copied_undo;
    Transaction third = spend(funding_id, 0, 8'500, 0xC3);
    TransactionUndo third_undo;
    assert(set.apply_transaction_accounting_only(third, 202, third_undo, &error));
    copied_undo = third_undo;
    assert(set.disconnect_transaction(third_undo, &error));
    const auto before_replay = set.size();
    assert(!set.disconnect_transaction(copied_undo, &error));
    assert(error == UtxoError::invalid_undo);
    assert(set.size() == before_replay);

    // Undo records cannot be transferred between different UTXO sets.
    Transaction fourth = spend(funding_id, 0, 8'000, 0xD4);
    TransactionUndo fourth_undo;
    assert(set.apply_transaction_accounting_only(fourth, 203, fourth_undo, &error));
    UtxoSet other_set;
    fund(other_set, funding_id);
    const auto other_size = other_set.size();
    assert(!other_set.disconnect_transaction(fourth_undo, &error));
    assert(error == UtxoError::invalid_undo);
    assert(other_set.size() == other_size);
    assert(set.disconnect_transaction(fourth_undo, &error));

    // A later unrecorded trusted-state mutation on the same set invalidates
    // an older undo rather than allowing rollback across unrelated state.
    UtxoSet mutated_set;
    fund(mutated_set, funding_id);
    Transaction fifth = spend(funding_id, 0, 7'500, 0xE5);
    TransactionUndo fifth_undo;
    assert(mutated_set.apply_transaction_accounting_only(
        fifth, 204, fifth_undo, &error));
    assert(mutated_set.add_coin(OutPoint{id(0x77), 0},
                                Coin{100, {0x51}, 1, false}));
    const auto mutated_size = mutated_set.size();
    assert(!mutated_set.disconnect_transaction(fifth_undo, &error));
    assert(error == UtxoError::invalid_undo);
    assert(mutated_set.size() == mutated_size);

    // After a transaction is disconnected from the active state, its txid may
    // be applied again on the restored branch; the new undo gets a new revision.
    TransactionUndo replay_undo;
    assert(set.apply_transaction_accounting_only(
        first, 205, replay_undo, &error));
    assert(replay_undo.is_valid());
    assert(set.disconnect_transaction(replay_undo, &error));

    // Script size is checked at the UTXO boundary, not trusted to the parser.
    assert(!set.add_coin(OutPoint{id(0x88), 0},
                         Coin{1, std::vector<std::uint8_t>(kMaximumScriptSize + 1, 0x51),
                              1, false}));

    std::cout << "ARVION undo hardening tests passed\n";
}
