#pragma once

#include "arvion/chain/block.hpp"

#include <cstddef>
#include <limits>
#include <cstdint>
#include <map>
#include <optional>
#include <set>
#include <utility>
#include <vector>

namespace arvion::chain {

inline constexpr std::uint64_t kMaximumMoney = 2'100'000'000'000'000ULL;
inline constexpr std::uint64_t kCoinbaseMaturity = 100;

struct OutPoint {
    Hash256 transaction_id{};
    std::uint32_t output_index{0};

    friend bool operator<(const OutPoint& left, const OutPoint& right) noexcept {
        if (left.transaction_id != right.transaction_id)
            return left.transaction_id < right.transaction_id;
        return left.output_index < right.output_index;
    }
};

struct Coin {
    std::uint64_t value{0};
    std::vector<std::uint8_t> locking_script;
    std::uint64_t height{0};
    bool coinbase{false};
};

enum class UtxoError {
    none,
    invalid_transaction,
    hash_unavailable,
    duplicate_input,
    missing_input,
    immature_coinbase,
    money_range,
    insufficient_input_value,
    duplicate_transaction_output,
    invalid_undo,
    authorization_failed,
    duplicate_transaction_id
};

class TransactionUndo {
public:
    TransactionUndo() = default;
    [[nodiscard]] bool is_valid() const noexcept { return valid_; }

private:
    friend class UtxoSet;

    Hash256 transaction_id_{};
    std::vector<std::pair<OutPoint, Coin>> spent_;
    std::vector<OutPoint> created_;
    std::uint64_t owner_id_{0};
    std::uint64_t parent_revision_{0};
    std::uint64_t applied_revision_{0};
    bool valid_{false};
};

class BlockUndo {
public:
    BlockUndo() = default;
    [[nodiscard]] bool is_valid() const noexcept { return valid_; }

private:
    friend class UtxoSet;

    Hash256 block_id_{};
    std::uint64_t block_height_{0};
    Hash256 coinbase_transaction_id_{};
    std::vector<OutPoint> coinbase_created_;
    std::vector<TransactionUndo> transactions_;
    std::uint64_t owner_id_{0};
    std::uint64_t parent_revision_{0};
    std::uint64_t coinbase_applied_revision_{0};
    std::uint64_t applied_revision_{0};
    bool valid_{false};
};

// Experimental in-memory UTXO state. Undo records are opaque, set-bound, and
// revision-ordered. This is not a persistent or complete block-consensus engine.
class UtxoSet {
public:
    UtxoSet();
    UtxoSet(const UtxoSet&) = delete;
    UtxoSet& operator=(const UtxoSet&) = delete;
    UtxoSet(UtxoSet&&) = delete;
    UtxoSet& operator=(UtxoSet&&) = delete;
    // Trusted chain-initialization/block-connection hook. It does not validate
    // the provenance of the coin; only value range and outpoint uniqueness.
    [[nodiscard]] bool add_coin(const OutPoint& outpoint, const Coin& coin);

    // Validates all v1 input signatures and output locking templates, then applies
    // accounting. Any failure leaves the UTXO set unchanged.
    [[nodiscard]] std::optional<std::uint64_t>
    apply_transaction(const Transaction& transaction,
                      std::uint64_t spend_height,
                      TransactionUndo& undo,
                      UtxoError* error = nullptr);

    // Low-level accounting-only primitive. Does not verify signatures/scripts.
    // Applies ordinary (non-coinbase) input/output accounting atomically.
    // Returns the fee in atomic ARV units on success.
    [[nodiscard]] std::optional<std::uint64_t>
    apply_transaction_accounting_only(const Transaction& transaction,
                                      std::uint64_t spend_height,
                                      TransactionUndo& undo,
                                      UtxoError* error = nullptr);

    // Connects a complete block against the expected parent and height.
    // All work is staged; failures leave this UTXO set unchanged.
    [[nodiscard]] BlockError connect_block(const Block& block,
                                           std::uint64_t expected_height,
                                           const Hash256& expected_previous_hash,
                                           BlockUndo& undo,
                                           UtxoError* utxo_error = nullptr);

    // Atomically disconnects the most recently connected block. Later blocks
    // must be disconnected first.
    [[nodiscard]] bool disconnect_block(BlockUndo& undo,
                                        UtxoError* error = nullptr);

    // Reverses a previously applied transaction. The undo record is consumed
    // only on success.
    [[nodiscard]] bool disconnect_transaction(TransactionUndo& undo,
                                               UtxoError* error = nullptr);

    [[nodiscard]] const Coin* find(const OutPoint& outpoint) const noexcept;
    [[nodiscard]] std::size_t size() const noexcept { return coins_.size(); }

private:
    [[nodiscard]] bool advance_revision() noexcept;

    std::map<OutPoint, Coin> coins_;
    std::set<Hash256> seen_transaction_ids_;
    std::set<OutPoint> known_outpoints_;
    std::uint64_t owner_id_{0};
    std::uint64_t current_revision_{0};
    std::uint64_t next_revision_{1};
};

} // namespace arvion::chain
