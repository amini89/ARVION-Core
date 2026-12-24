#include "arvion/chain/authorization.hpp"

#include <secp256k1.h>

#include <algorithm>
#include <array>
#include <memory>
#include <span>
#include <vector>

namespace arvion::chain {
namespace {

void set_error(AuthorizationError* error, AuthorizationError value) noexcept {
    if (error != nullptr) *error = value;
}

void append_u32(std::vector<std::uint8_t>& out, std::uint32_t value) {
    for (unsigned i = 0; i < 4; ++i)
        out.push_back(static_cast<std::uint8_t>(value >> (8U * i)));
}

void append_u64(std::vector<std::uint8_t>& out, std::uint64_t value) {
    for (unsigned i = 0; i < 8; ++i)
        out.push_back(static_cast<std::uint8_t>(value >> (8U * i)));
}

void append_compact_size(std::vector<std::uint8_t>& out, std::uint64_t value) {
    if (value < 253) {
        out.push_back(static_cast<std::uint8_t>(value));
    } else if (value <= 0xFFFFULL) {
        out.push_back(253);
        out.push_back(static_cast<std::uint8_t>(value));
        out.push_back(static_cast<std::uint8_t>(value >> 8U));
    } else if (value <= 0xFFFFFFFFULL) {
        out.push_back(254);
        append_u32(out, static_cast<std::uint32_t>(value));
    } else {
        out.push_back(255);
        append_u64(out, value);
    }
}

using ContextPtr = std::unique_ptr<secp256k1_context,
                                   decltype(&secp256k1_context_destroy)>;

ContextPtr make_context() {
    return ContextPtr(secp256k1_context_create(SECP256K1_CONTEXT_NONE),
                      &secp256k1_context_destroy);
}

} // namespace

bool validate_locking_script(std::span<const std::uint8_t> locking_script,
                            AuthorizationError* error) {
    set_error(error, AuthorizationError::none);
    if (locking_script.size() != 34 || locking_script[0] != 0x01) {
        set_error(error, AuthorizationError::unsupported_locking_script);
        return false;
    }
    auto context = make_context();
    if (!context) {
        set_error(error, AuthorizationError::invalid_public_key);
        return false;
    }
    secp256k1_pubkey public_key{};
    if (secp256k1_ec_pubkey_parse(context.get(), &public_key,
                                  locking_script.data() + 1, 33) != 1) {
        set_error(error, AuthorizationError::invalid_public_key);
        return false;
    }
    return true;
}

std::optional<Hash256>
compute_signature_hash(const Transaction& transaction,
                       std::size_t input_index,
                       const Coin& spent_coin,
                       AuthorizationError* error) {
    set_error(error, AuthorizationError::none);
    if (!encode_transaction(transaction)) {
        set_error(error, AuthorizationError::invalid_transaction);
        return std::nullopt;
    }
    if (input_index >= transaction.inputs.size() ||
        input_index > UINT32_MAX) {
        set_error(error, AuthorizationError::input_index_out_of_range);
        return std::nullopt;
    }
    if (spent_coin.value > kMaximumMoney ||
        spent_coin.locking_script.size() > kMaximumScriptSize) {
        set_error(error, AuthorizationError::invalid_spent_output);
        return std::nullopt;
    }
    if (spent_coin.locking_script.size() != 34 ||
        spent_coin.locking_script[0] != 0x01) {
        set_error(error, AuthorizationError::unsupported_locking_script);
        return std::nullopt;
    }

    std::vector<std::uint8_t> preimage;
    preimage.reserve(128 + transaction.inputs.size() * 40 +
                     transaction.outputs.size() * 16);
    constexpr std::array<std::uint8_t, 17> domain{
        'A','R','V','I','O','N','/','S','I','G','H','A','S','H','/','V','1'
    };
    preimage.insert(preimage.end(), domain.begin(), domain.end());

    append_u32(preimage, transaction.version);
    append_compact_size(preimage, transaction.inputs.size());
    for (const auto& input : transaction.inputs) {
        preimage.insert(preimage.end(), input.previous_transaction_id.begin(),
                        input.previous_transaction_id.end());
        append_u32(preimage, input.previous_output_index);
        append_u32(preimage, input.sequence);
    }

    append_compact_size(preimage, transaction.outputs.size());
    for (const auto& output : transaction.outputs) {
        append_u64(preimage, output.value);
        append_compact_size(preimage, output.locking_script.size());
        preimage.insert(preimage.end(), output.locking_script.begin(),
                        output.locking_script.end());
    }
    append_u32(preimage, transaction.lock_time);
    append_u32(preimage, static_cast<std::uint32_t>(input_index));
    append_u64(preimage, spent_coin.value);
    append_compact_size(preimage, spent_coin.locking_script.size());
    preimage.insert(preimage.end(), spent_coin.locking_script.begin(),
                    spent_coin.locking_script.end());

    const auto digest = compute_sha256d(preimage);
    if (!digest) set_error(error, AuthorizationError::hash_unavailable);
    return digest;
}

bool verify_input_authorization(const Transaction& transaction,
                                std::size_t input_index,
                                const Coin& spent_coin,
                                AuthorizationError* error) {
    set_error(error, AuthorizationError::none);
    if (input_index >= transaction.inputs.size()) {
        set_error(error, AuthorizationError::input_index_out_of_range);
        return false;
    }
    const auto& unlocking = transaction.inputs[input_index].unlocking_script;
    if (unlocking.size() != 64) {
        set_error(error, AuthorizationError::invalid_unlocking_script);
        return false;
    }
    const auto digest = compute_signature_hash(transaction, input_index,
                                               spent_coin, error);
    if (!digest) return false;

    const auto& locking = spent_coin.locking_script;
    if (locking.size() != 34 || locking[0] != 0x01) {
        set_error(error, AuthorizationError::unsupported_locking_script);
        return false;
    }

    auto context = make_context();
    if (!context) {
        set_error(error, AuthorizationError::invalid_public_key);
        return false;
    }
    secp256k1_pubkey public_key{};
    if (secp256k1_ec_pubkey_parse(context.get(), &public_key,
                                  locking.data() + 1, 33) != 1) {
        set_error(error, AuthorizationError::invalid_public_key);
        return false;
    }

    secp256k1_ecdsa_signature signature{};
    if (secp256k1_ecdsa_signature_parse_compact(context.get(), &signature,
                                                 unlocking.data()) != 1) {
        set_error(error, AuthorizationError::invalid_signature);
        return false;
    }
    if (secp256k1_ecdsa_signature_normalize(context.get(), nullptr,
                                             &signature) != 0) {
        set_error(error, AuthorizationError::invalid_signature);
        return false;
    }
    if (secp256k1_ecdsa_verify(context.get(), &signature, digest->data(),
                               &public_key) != 1) {
        set_error(error, AuthorizationError::invalid_signature);
        return false;
    }
    return true;
}

} // namespace arvion::chain
