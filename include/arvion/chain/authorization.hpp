#pragma once

#include "arvion/chain/utxo.hpp"

#include <cstddef>
#include <cstdint>
#include <optional>
#include <span>

namespace arvion::chain {

enum class AuthorizationError {
    none,
    invalid_transaction,
    input_index_out_of_range,
    invalid_spent_output,
    unsupported_locking_script,
    invalid_unlocking_script,
    invalid_public_key,
    invalid_signature,
    hash_unavailable
};

// Validates the exact v1 locking template and compressed public key.
[[nodiscard]] bool
validate_locking_script(std::span<const std::uint8_t> locking_script,
                        AuthorizationError* error = nullptr);

// Computes the v1 signature digest for one input. The spent coin MUST come
// from the trusted UTXO set, not from transaction-supplied data.
[[nodiscard]] std::optional<Hash256>
compute_signature_hash(const Transaction& transaction,
                       std::size_t input_index,
                       const Coin& spent_coin,
                       AuthorizationError* error = nullptr);

// Verifies the fixed v1 compressed-key / compact-low-S ECDSA template.
// This verifies authorization only; it does not apply accounting or perform
// complete transaction/block consensus validation.
[[nodiscard]] bool
verify_input_authorization(const Transaction& transaction,
                           std::size_t input_index,
                           const Coin& spent_coin,
                           AuthorizationError* error = nullptr);

} // namespace arvion::chain
