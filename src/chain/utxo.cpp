#include "arvion/chain/utxo.hpp"
#include "arvion/chain/authorization.hpp"

#include <limits>
#include <map>
#include <set>
#include <utility>

namespace arvion::chain {
namespace {

void set_error(UtxoError* error, UtxoError value) noexcept {
    if (error != nullptr) *error = value;
}

bool add_money(std::uint64_t& total, std::uint64_t value) noexcept {
    if (value > kMaximumMoney || total > kMaximumMoney - value) return false;
    total += value;
    return true;
}

} // namespace

std::optional<std::uint64_t>
UtxoSet::apply_transaction(const Transaction& transaction,
                           std::uint64_t spend_height,
                           TransactionUndo& undo,
                           UtxoError* error) {
    set_error(error, UtxoError::none);
    if (undo.valid || transaction.inputs.empty() || transaction.outputs.empty() ||
        transaction.inputs.size() > kMaximumTransactionElements ||
        transaction.outputs.size() > kMaximumTransactionElements ||
        transaction.version != kTransactionVersion ||
        !encode_transaction(transaction)) {
        set_error(error, UtxoError::invalid_transaction);
        return std::nullopt;
    }

    std::set<OutPoint> unique_inputs;
    std::vector<const Coin*> spent_coins;
    spent_coins.reserve(transaction.inputs.size());

    // Resolve the complete input set before running expensive cryptography.
    // This gives deterministic missing/duplicate/maturity errors and ensures
    // every verifier uses a stable, trusted coin snapshot.
    for (const auto& input : transaction.inputs) {
        const OutPoint outpoint{input.previous_transaction_id,
                                input.previous_output_index};
        if (!unique_inputs.insert(outpoint).second) {
            set_error(error, UtxoError::duplicate_input);
            return std::nullopt;
        }
        const auto it = coins_.find(outpoint);
        if (it == coins_.end()) {
            set_error(error, UtxoError::missing_input);
            return std::nullopt;
        }
        const Coin& coin = it->second;
        if (coin.coinbase &&
            (spend_height < coin.height ||
             spend_height - coin.height < kCoinbaseMaturity)) {
            set_error(error, UtxoError::immature_coinbase);
            return std::nullopt;
        }
        spent_coins.push_back(&coin);
    }

    for (std::size_t i = 0; i < spent_coins.size(); ++i) {
        AuthorizationError auth_error = AuthorizationError::none;
        if (!verify_input_authorization(transaction, i, *spent_coins[i],
                                        &auth_error)) {
            set_error(error, auth_error == AuthorizationError::hash_unavailable
                                 ? UtxoError::hash_unavailable
                                 : UtxoError::authorization_failed);
            return std::nullopt;
        }
    }

    for (const auto& output : transaction.outputs) {
        AuthorizationError auth_error = AuthorizationError::none;
        if (output.value > kMaximumMoney ||
            !validate_locking_script(output.locking_script, &auth_error)) {
            set_error(error, UtxoError::authorization_failed);
            return std::nullopt;
        }
    }

    return apply_transaction_accounting_only(transaction, spend_height, undo, error);
}

bool UtxoSet::add_coin(const OutPoint& outpoint, const Coin& coin) {
    if (coin.value > kMaximumMoney) return false;
    return coins_.emplace(outpoint, coin).second;
}

std::optional<std::uint64_t>
UtxoSet::apply_transaction_accounting_only(const Transaction& transaction,
                                           std::uint64_t spend_height,
                                           TransactionUndo& undo,
                                           UtxoError* error) {
    set_error(error, UtxoError::none);
    if (undo.valid || transaction.inputs.empty() || transaction.outputs.empty() ||
        transaction.inputs.size() > kMaximumTransactionElements ||
        transaction.outputs.size() > kMaximumTransactionElements ||
        transaction.version != kTransactionVersion) {
        set_error(error, UtxoError::invalid_transaction);
        return std::nullopt;
    }

    const auto txid = compute_transaction_id(transaction);
    if (!txid) {
        set_error(error, UtxoError::hash_unavailable);
        return std::nullopt;
    }

    std::set<OutPoint> unique_inputs;
    std::vector<std::pair<OutPoint, Coin>> spent;
    spent.reserve(transaction.inputs.size());
    std::uint64_t input_total = 0;
    for (const auto& input : transaction.inputs) {
        const OutPoint outpoint{input.previous_transaction_id,
                                input.previous_output_index};
        if (!unique_inputs.insert(outpoint).second) {
            set_error(error, UtxoError::duplicate_input);
            return std::nullopt;
        }
        const auto it = coins_.find(outpoint);
        if (it == coins_.end()) {
            set_error(error, UtxoError::missing_input);
            return std::nullopt;
        }
        const Coin& coin = it->second;
        if (coin.coinbase &&
            (spend_height < coin.height ||
             spend_height - coin.height < kCoinbaseMaturity)) {
            set_error(error, UtxoError::immature_coinbase);
            return std::nullopt;
        }
        if (!add_money(input_total, coin.value)) {
            set_error(error, UtxoError::money_range);
            return std::nullopt;
        }
        spent.emplace_back(outpoint, coin);
    }

    std::uint64_t output_total = 0;
    for (const auto& output : transaction.outputs) {
        if (!add_money(output_total, output.value)) {
            set_error(error, UtxoError::money_range);
            return std::nullopt;
        }
    }
    if (input_total < output_total) {
        set_error(error, UtxoError::insufficient_input_value);
        return std::nullopt;
    }

    std::vector<OutPoint> created;
    created.reserve(transaction.outputs.size());
    std::map<OutPoint, Coin> staged_outputs;
    for (std::size_t i = 0; i < transaction.outputs.size(); ++i) {
        if (i > std::numeric_limits<std::uint32_t>::max()) {
            set_error(error, UtxoError::invalid_transaction);
            return std::nullopt;
        }
        OutPoint outpoint{*txid, static_cast<std::uint32_t>(i)};
        if (coins_.contains(outpoint)) {
            set_error(error, UtxoError::duplicate_transaction_output);
            return std::nullopt;
        }
        const auto& output = transaction.outputs[i];
        Coin coin{output.value, output.locking_script, spend_height, false};
        if (!staged_outputs.emplace(outpoint, std::move(coin)).second) {
            set_error(error, UtxoError::duplicate_transaction_output);
            return std::nullopt;
        }
        created.push_back(outpoint);
    }

    // Prepare the undo record before mutating live state. Map node transfers
    // avoid allocating during the commit/rollback phase.
    TransactionUndo prepared;
    prepared.transaction_id = *txid;
    prepared.spent = spent;
    prepared.created = created;
    prepared.valid = true;

    std::map<OutPoint, Coin> extracted_spent;
    for (const auto& item : spent) {
        auto node = coins_.extract(item.first);
        if (node.empty()) {
            // This should be unreachable in single-threaded use; restore any
            // already extracted nodes before reporting failure.
            coins_.merge(extracted_spent);
            set_error(error, UtxoError::missing_input);
            return std::nullopt;
        }
        extracted_spent.insert(std::move(node));
    }
    coins_.merge(staged_outputs);
    undo = std::move(prepared);
    return input_total - output_total;
}

bool UtxoSet::disconnect_transaction(TransactionUndo& undo, UtxoError* error) {
    set_error(error, UtxoError::none);
    if (!undo.valid) {
        set_error(error, UtxoError::invalid_undo);
        return false;
    }

    std::map<OutPoint, Coin> staged_restore;
    for (const auto& item : undo.spent) {
        if (coins_.contains(item.first) ||
            !staged_restore.emplace(item.first, item.second).second) {
            set_error(error, UtxoError::invalid_undo);
            return false;
        }
    }
    for (const auto& outpoint : undo.created) {
        if (!coins_.contains(outpoint)) {
            set_error(error, UtxoError::invalid_undo);
            return false;
        }
    }

    std::map<OutPoint, Coin> removed_outputs;
    for (const auto& outpoint : undo.created) {
        auto node = coins_.extract(outpoint);
        if (node.empty()) {
            coins_.merge(removed_outputs);
            set_error(error, UtxoError::invalid_undo);
            return false;
        }
        removed_outputs.insert(std::move(node));
    }
    coins_.merge(staged_restore);
    undo = TransactionUndo{};
    return true;
}

const Coin* UtxoSet::find(const OutPoint& outpoint) const noexcept {
    const auto it = coins_.find(outpoint);
    return it == coins_.end() ? nullptr : &it->second;
}

} // namespace arvion::chain
