#include "arvion/chain/transaction.hpp"

#include <algorithm>
#include <array>
#include <limits>
#include <utility>

#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <bcrypt.h>
#else
#include <openssl/evp.h>
#endif

namespace arvion::chain {
namespace {

void set_error(TransactionError* error, TransactionError value) noexcept {
    if (error != nullptr) *error = value;
}

void write_u32(std::vector<std::uint8_t>& out, std::uint32_t value) {
    for (unsigned i = 0; i < 4; ++i)
        out.push_back(static_cast<std::uint8_t>(value >> (8U * i)));
}

void write_u64(std::vector<std::uint8_t>& out, std::uint64_t value) {
    for (unsigned i = 0; i < 8; ++i)
        out.push_back(static_cast<std::uint8_t>(value >> (8U * i)));
}

void write_compact_size(std::vector<std::uint8_t>& out, std::uint64_t value) {
    if (value < 253) {
        out.push_back(static_cast<std::uint8_t>(value));
    } else if (value <= 0xFFFFULL) {
        out.push_back(253);
        out.push_back(static_cast<std::uint8_t>(value));
        out.push_back(static_cast<std::uint8_t>(value >> 8U));
    } else if (value <= 0xFFFFFFFFULL) {
        out.push_back(254);
        write_u32(out, static_cast<std::uint32_t>(value));
    } else {
        out.push_back(255);
        write_u64(out, value);
    }
}

class Reader {
public:
    explicit Reader(std::span<const std::uint8_t> bytes) : bytes_(bytes) {}

    bool read_u8(std::uint8_t& value) {
        if (position_ >= bytes_.size()) return false;
        value = bytes_[position_++];
        return true;
    }

    bool read_u32(std::uint32_t& value) {
        if (remaining() < 4) return false;
        value = 0;
        for (unsigned i = 0; i < 4; ++i)
            value |= static_cast<std::uint32_t>(bytes_[position_++]) << (8U * i);
        return true;
    }

    bool read_u64(std::uint64_t& value) {
        if (remaining() < 8) return false;
        value = 0;
        for (unsigned i = 0; i < 8; ++i)
            value |= static_cast<std::uint64_t>(bytes_[position_++]) << (8U * i);
        return true;
    }

    bool read_bytes(std::uint8_t* destination, std::size_t count) {
        if (remaining() < count) return false;
        std::copy_n(bytes_.begin() + static_cast<std::ptrdiff_t>(position_),
                    count, destination);
        position_ += count;
        return true;
    }

    bool read_vector(std::vector<std::uint8_t>& destination, std::size_t count) {
        if (remaining() < count) return false;
        destination.assign(bytes_.begin() + static_cast<std::ptrdiff_t>(position_),
                           bytes_.begin() + static_cast<std::ptrdiff_t>(position_ + count));
        position_ += count;
        return true;
    }

    bool read_compact_size(std::uint64_t& value, TransactionError* error) {
        std::uint8_t prefix = 0;
        if (!read_u8(prefix)) {
            set_error(error, TransactionError::malformed_encoding);
            return false;
        }
        if (prefix < 253) {
            value = prefix;
            return true;
        }
        if (prefix == 253) {
            std::uint8_t a = 0, b = 0;
            if (!read_u8(a) || !read_u8(b)) {
                set_error(error, TransactionError::malformed_encoding);
                return false;
            }
            value = static_cast<std::uint64_t>(a) |
                    (static_cast<std::uint64_t>(b) << 8U);
            if (value < 253) {
                set_error(error, TransactionError::non_canonical_integer);
                return false;
            }
            return true;
        }
        if (prefix == 254) {
            std::uint32_t v = 0;
            if (!read_u32(v)) {
                set_error(error, TransactionError::malformed_encoding);
                return false;
            }
            value = v;
            if (value <= 0xFFFFULL) {
                set_error(error, TransactionError::non_canonical_integer);
                return false;
            }
            return true;
        }
        if (!read_u64(value)) {
            set_error(error, TransactionError::malformed_encoding);
            return false;
        }
        if (value <= 0xFFFFFFFFULL) {
            set_error(error, TransactionError::non_canonical_integer);
            return false;
        }
        return true;
    }

    std::size_t remaining() const noexcept { return bytes_.size() - position_; }
    bool finished() const noexcept { return position_ == bytes_.size(); }

private:
    std::span<const std::uint8_t> bytes_;
    std::size_t position_{0};
};

bool valid_shape(const Transaction& tx, TransactionError* error) noexcept {
    if (tx.version != kTransactionVersion) {
        set_error(error, TransactionError::unsupported_version);
        return false;
    }
    if (tx.inputs.empty()) {
        set_error(error, TransactionError::empty_inputs);
        return false;
    }
    if (tx.outputs.empty()) {
        set_error(error, TransactionError::empty_outputs);
        return false;
    }
    if (tx.inputs.size() > kMaximumTransactionElements ||
        tx.outputs.size() > kMaximumTransactionElements) {
        set_error(error, TransactionError::too_many_elements);
        return false;
    }
    for (const auto& input : tx.inputs) {
        if (input.unlocking_script.size() > kMaximumScriptSize) {
            set_error(error, TransactionError::script_too_large);
            return false;
        }
    }
    for (const auto& output : tx.outputs) {
        if (output.locking_script.size() > kMaximumScriptSize) {
            set_error(error, TransactionError::script_too_large);
            return false;
        }
    }
    return true;
}

std::optional<std::array<std::uint8_t, 32>>
sha256(std::span<const std::uint8_t> bytes) {
    std::array<std::uint8_t, 32> digest{};
#ifdef _WIN32
    BCRYPT_ALG_HANDLE algorithm = nullptr;
    BCRYPT_HASH_HANDLE hash = nullptr;
    NTSTATUS status = BCryptOpenAlgorithmProvider(&algorithm, BCRYPT_SHA256_ALGORITHM,
                                                   nullptr, 0);
    if (status < 0) return std::nullopt;
    status = BCryptCreateHash(algorithm, &hash, nullptr, 0, nullptr, 0, 0);
    if (status >= 0 && !bytes.empty())
        status = BCryptHashData(hash, const_cast<PUCHAR>(bytes.data()),
                                static_cast<ULONG>(bytes.size()), 0);
    if (status >= 0)
        status = BCryptFinishHash(hash, digest.data(),
                                  static_cast<ULONG>(digest.size()), 0);
    if (hash != nullptr) BCryptDestroyHash(hash);
    BCryptCloseAlgorithmProvider(algorithm, 0);
    if (status < 0) return std::nullopt;
#else
    EVP_MD_CTX* context = EVP_MD_CTX_new();
    if (context == nullptr) return std::nullopt;
    unsigned int length = 0;
    const bool ok = EVP_DigestInit_ex(context, EVP_sha256(), nullptr) == 1 &&
                    EVP_DigestUpdate(context, bytes.data(), bytes.size()) == 1 &&
                    EVP_DigestFinal_ex(context, digest.data(), &length) == 1 &&
                    length == digest.size();
    EVP_MD_CTX_free(context);
    if (!ok) return std::nullopt;
#endif
    return digest;
}

} // namespace

std::optional<Hash256> compute_sha256d(std::span<const std::uint8_t> bytes) {
    const auto first = sha256(bytes);
    if (!first) return std::nullopt;
    return sha256(*first);
}

std::optional<std::vector<std::uint8_t>>
encode_transaction(const Transaction& transaction) {
    TransactionError error = TransactionError::none;
    if (!valid_shape(transaction, &error)) return std::nullopt;

    std::vector<std::uint8_t> out;
    out.reserve(128);
    write_u32(out, transaction.version);
    write_compact_size(out, transaction.inputs.size());
    for (const auto& input : transaction.inputs) {
        out.insert(out.end(), input.previous_transaction_id.begin(),
                   input.previous_transaction_id.end());
        write_u32(out, input.previous_output_index);
        write_compact_size(out, input.unlocking_script.size());
        out.insert(out.end(), input.unlocking_script.begin(),
                   input.unlocking_script.end());
        write_u32(out, input.sequence);
        if (out.size() > kMaximumTransactionSize) return std::nullopt;
    }

    write_compact_size(out, transaction.outputs.size());
    for (const auto& output : transaction.outputs) {
        write_u64(out, output.value);
        write_compact_size(out, output.locking_script.size());
        out.insert(out.end(), output.locking_script.begin(),
                   output.locking_script.end());
        if (out.size() > kMaximumTransactionSize) return std::nullopt;
    }
    write_u32(out, transaction.lock_time);
    if (out.size() > kMaximumTransactionSize) return std::nullopt;
    return out;
}

std::optional<Transaction>
decode_transaction(std::span<const std::uint8_t> bytes, TransactionError* error) {
    set_error(error, TransactionError::none);
    if (bytes.size() > kMaximumTransactionSize) {
        set_error(error, TransactionError::transaction_too_large);
        return std::nullopt;
    }

    Reader reader(bytes);
    Transaction tx;
    if (!reader.read_u32(tx.version)) {
        set_error(error, TransactionError::malformed_encoding);
        return std::nullopt;
    }
    std::uint64_t input_count = 0;
    if (!reader.read_compact_size(input_count, error)) return std::nullopt;
    if (input_count == 0) {
        set_error(error, TransactionError::empty_inputs);
        return std::nullopt;
    }
    if (input_count > kMaximumTransactionElements) {
        set_error(error, TransactionError::too_many_elements);
        return std::nullopt;
    }

    tx.inputs.reserve(static_cast<std::size_t>(input_count));
    for (std::uint64_t i = 0; i < input_count; ++i) {
        TransactionInput input;
        if (!reader.read_bytes(input.previous_transaction_id.data(), 32) ||
            !reader.read_u32(input.previous_output_index)) {
            set_error(error, TransactionError::malformed_encoding);
            return std::nullopt;
        }
        std::uint64_t script_size = 0;
        if (!reader.read_compact_size(script_size, error)) return std::nullopt;
        if (script_size > kMaximumScriptSize) {
            set_error(error, TransactionError::script_too_large);
            return std::nullopt;
        }
        if (!reader.read_vector(input.unlocking_script,
                                static_cast<std::size_t>(script_size)) ||
            !reader.read_u32(input.sequence)) {
            set_error(error, TransactionError::malformed_encoding);
            return std::nullopt;
        }
        tx.inputs.push_back(std::move(input));
    }

    std::uint64_t output_count = 0;
    if (!reader.read_compact_size(output_count, error)) return std::nullopt;
    if (output_count == 0) {
        set_error(error, TransactionError::empty_outputs);
        return std::nullopt;
    }
    if (output_count > kMaximumTransactionElements) {
        set_error(error, TransactionError::too_many_elements);
        return std::nullopt;
    }

    tx.outputs.reserve(static_cast<std::size_t>(output_count));
    for (std::uint64_t i = 0; i < output_count; ++i) {
        TransactionOutput output;
        if (!reader.read_u64(output.value)) {
            set_error(error, TransactionError::malformed_encoding);
            return std::nullopt;
        }
        std::uint64_t script_size = 0;
        if (!reader.read_compact_size(script_size, error)) return std::nullopt;
        if (script_size > kMaximumScriptSize) {
            set_error(error, TransactionError::script_too_large);
            return std::nullopt;
        }
        if (!reader.read_vector(output.locking_script,
                                static_cast<std::size_t>(script_size))) {
            set_error(error, TransactionError::malformed_encoding);
            return std::nullopt;
        }
        tx.outputs.push_back(std::move(output));
    }

    if (!reader.read_u32(tx.lock_time)) {
        set_error(error, TransactionError::malformed_encoding);
        return std::nullopt;
    }
    if (!reader.finished()) {
        set_error(error, TransactionError::trailing_data);
        return std::nullopt;
    }
    if (!valid_shape(tx, error)) return std::nullopt;
    return tx;
}

std::optional<Hash256> compute_transaction_id(const Transaction& transaction) {
    const auto encoded = encode_transaction(transaction);
    if (!encoded) return std::nullopt;
    return compute_sha256d(*encoded);
}

} // namespace arvion::chain