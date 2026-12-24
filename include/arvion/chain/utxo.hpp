#pragma once

#include "arvion/chain/transaction.hpp"

#include <cstddef>
#include <cstdint>
#include <map>
#include <optional>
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
    authorization_failed
};

struct TransactionUndo {
    Hash256 transaction_id{};
    std::vector<std::pair<OutPoint, Coin>> spent;
    std::vector<OutPoint> created;
    bool valid{false};
};

// Experimental UTXO state. The validated entry point verifies the fixed v1
// signature template, but coinbase/block consensus and undo hardening remain open.
class UtxoSet {
public:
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

    // Reverses a previously applied transaction. The undo record is consumed
    // only on success.
    [[nodiscard]] bool disconnect_transaction(TransactionUndo& undo,
                                               UtxoError* error = nullptr);

    [[nodiscard]] const Coin* find(const OutPoint& outpoint) const noexcept;
    [[nodiscard]] std::size_t size() const noexcept { return coins_.size(); }

private:
    std::map<OutPoint, Coin> coins_;
};

} // namespace arvion::chain
