#include "arvion/chain/utxo.hpp"
#include "arvion/chain/authorization.hpp"

#include <limits>
#include <atomic>
#include <map>
#include <set>
#include <utility>

namespace arvion::chain {
namespace {

std::atomic<std::uint64_t> g_next_utxo_owner_id{1};

void set_error(UtxoError* error, UtxoError value) noexcept {
    if (error != nullptr) *error = value;
}

bool add_money(std::uint64_t& total, std::uint64_t value) noexcept {
    if (value > kMaximumMoney || total > kMaximumMoney - value) return false;
    total += value;
    return true;
}

} // namespace

UtxoSet::UtxoSet()
    : owner_id_(g_next_utxo_owner_id.fetch_add(1, std::memory_order_relaxed)) {}

bool UtxoSet::advance_revision() noexcept {
    if (next_revision_ == std::numeric_limits<std::uint64_t>::max()) return false;
    current_revision_ = next_revision_++;
    return true;
}

std::optional<std::uint64_t>
UtxoSet::apply_transaction(const Transaction& transaction,
                           std::uint64_t spend_height,
                           TransactionUndo& undo,
                           UtxoError* error) {
    set_error(error, UtxoError::none);
    if (undo.valid_ || transaction.inputs.empty() || transaction.outputs.empty() ||
        transaction.inputs.size() > kMaximumTransactionElements ||
        transaction.outputs.size() > kMaximumTransactionElements ||
        transaction.version != kTransactionVersion ||
        !encode_transaction(transaction)) {
        set_error(error, UtxoError::invalid_transaction);
        return std::nullopt;
    }
    const auto txid = compute_transaction_id(transaction);
    if (!txid) {
        set_error(error, UtxoError::hash_unavailable);
        return std::nullopt;
    }
    if (seen_transaction_ids_.contains(*txid)) {
        set_error(error, UtxoError::duplicate_transaction_id);
        return std::nullopt;
    }
    if (owner_id_ == 0 ||
        next_revision_ == std::numeric_limits<std::uint64_t>::max()) {
        set_error(error, UtxoError::invalid_undo);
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
    if (owner_id_ == 0 || coin.value > kMaximumMoney ||
        coin.locking_script.size() > kMaximumScriptSize ||
        next_revision_ == std::numeric_limits<std::uint64_t>::max()) {
        return false;
    }

    if (known_outpoints_.contains(outpoint)) return false;

    std::set<Hash256> staged_seen;
    std::set<OutPoint> staged_known;
    if (!seen_transaction_ids_.contains(outpoint.transaction_id) &&
        !staged_seen.emplace(outpoint.transaction_id).second) {
        return false;
    }
    if (!staged_known.emplace(outpoint).second) return false;

    const auto [it, inserted] = coins_.emplace(outpoint, coin);
    (void)it;
    if (!inserted) return false;

    // Node transfers are allocation-free after the coin insertion succeeds.
    seen_transaction_ids_.merge(staged_seen);
    known_outpoints_.merge(staged_known);
    return advance_revision();
}

std::optional<std::uint64_t>
UtxoSet::apply_transaction_accounting_only(const Transaction& transaction,
                                           std::uint64_t spend_height,
                                           TransactionUndo& undo,
                                           UtxoError* error) {
    set_error(error, UtxoError::none);
    if (undo.valid_ || transaction.inputs.empty() || transaction.outputs.empty() ||
        transaction.inputs.size() > kMaximumTransactionElements ||
        transaction.outputs.size() > kMaximumTransactionElements ||
        transaction.version != kTransactionVersion ||
        !encode_transaction(transaction)) {
        set_error(error, UtxoError::invalid_transaction);
        return std::nullopt;
    }

    const auto txid = compute_transaction_id(transaction);
    if (!txid) {
        set_error(error, UtxoError::hash_unavailable);
        return std::nullopt;
    }
    if (seen_transaction_ids_.contains(*txid)) {
        set_error(error, UtxoError::duplicate_transaction_id);
        return std::nullopt;
    }
    if (owner_id_ == 0 ||
        next_revision_ == std::numeric_limits<std::uint64_t>::max()) {
        set_error(error, UtxoError::invalid_undo);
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
        if (output.locking_script.size() > kMaximumScriptSize) {
            set_error(error, UtxoError::invalid_transaction);
            return std::nullopt;
        }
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
    std::set<Hash256> staged_seen;
    std::set<OutPoint> staged_known;
    if (!staged_seen.emplace(*txid).second) {
        set_error(error, UtxoError::duplicate_transaction_id);
        return std::nullopt;
    }
    for (const auto& outpoint : created) {
        if (known_outpoints_.contains(outpoint) ||
            !staged_known.emplace(outpoint).second) {
            set_error(error, UtxoError::duplicate_transaction_output);
            return std::nullopt;
        }
    }

    TransactionUndo prepared;
    prepared.transaction_id_ = *txid;
    prepared.spent_ = spent;
    prepared.created_ = created;
    prepared.owner_id_ = owner_id_;
    prepared.parent_revision_ = current_revision_;
    prepared.applied_revision_ = next_revision_;
    prepared.valid_ = true;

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
    seen_transaction_ids_.merge(staged_seen);
    known_outpoints_.merge(staged_known);
    current_revision_ = next_revision_++;
    undo = std::move(prepared);
    return input_total - output_total;
}

bool UtxoSet::disconnect_transaction(TransactionUndo& undo, UtxoError* error) {
    set_error(error, UtxoError::none);
    if (!undo.valid_ || undo.owner_id_ != owner_id_ ||
        undo.applied_revision_ != current_revision_ ||
        undo.spent_.empty() || undo.created_.empty() ||
        undo.applied_revision_ == undo.parent_revision_ ||
        !seen_transaction_ids_.contains(undo.transaction_id_)) {
        set_error(error, UtxoError::invalid_undo);
        return false;
    }

    std::set<OutPoint> unique_spent;
    std::set<OutPoint> unique_created;
    std::map<OutPoint, Coin> staged_restore;
    for (const auto& item : undo.spent_) {
        if (item.second.value > kMaximumMoney ||
            item.second.locking_script.size() > kMaximumScriptSize ||
            !unique_spent.insert(item.first).second ||
            !known_outpoints_.contains(item.first) ||
            coins_.contains(item.first) ||
            !staged_restore.emplace(item.first, item.second).second) {
            set_error(error, UtxoError::invalid_undo);
            return false;
        }
    }

    for (std::size_t i = 0; i < undo.created_.size(); ++i) {
        const auto& outpoint = undo.created_[i];
        if (outpoint.transaction_id != undo.transaction_id_ ||
            outpoint.output_index != i ||
            !unique_created.insert(outpoint).second ||
            unique_spent.contains(outpoint) ||
            !known_outpoints_.contains(outpoint) ||
            !coins_.contains(outpoint)) {
            set_error(error, UtxoError::invalid_undo);
            return false;
        }
    }

    std::map<OutPoint, Coin> removed_outputs;
    for (const auto& outpoint : undo.created_) {
        auto node = coins_.extract(outpoint);
        if (node.empty()) {
            coins_.merge(removed_outputs);
            set_error(error, UtxoError::invalid_undo);
            return false;
        }
        removed_outputs.insert(std::move(node));
    }

    coins_.merge(staged_restore);
    seen_transaction_ids_.erase(undo.transaction_id_);
    for (const auto& outpoint : undo.created_) known_outpoints_.erase(outpoint);
    current_revision_ = undo.parent_revision_;
    undo = TransactionUndo{};
    return true;
}

const Coin* UtxoSet::find(const OutPoint& outpoint) const noexcept {
    const auto it = coins_.find(outpoint);
    return it == coins_.end() ? nullptr : &it->second;
}

} // namespace arvion::chain
