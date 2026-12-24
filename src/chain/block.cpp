#include "arvion/chain/block.hpp"

#include "arvion/chain/merkle.hpp"
#include "arvion/chain/authorization.hpp"
#include "arvion/chain/utxo.hpp"
#include "arvion/consensus/monetary.hpp"

#include <algorithm>
#include <array>
#include <limits>
#include <set>
#include <limits>
#include <utility>

namespace arvion::chain {
namespace {

void set_error(BlockError* error, BlockError value) noexcept {
    if (error != nullptr) *error = value;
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
        for (unsigned i = 0; i < 4; ++i)
            out.push_back(static_cast<std::uint8_t>(value >> (8U * i)));
    } else {
        out.push_back(255);
        for (unsigned i = 0; i < 8; ++i)
            out.push_back(static_cast<std::uint8_t>(value >> (8U * i)));
    }
}

class Reader {
public:
    explicit Reader(std::span<const std::uint8_t> bytes) : bytes_(bytes) {}

    bool read_compact_size(std::uint64_t& value, BlockError* error) {
        std::uint8_t prefix = 0;
        if (!read_u8(prefix)) {
            set_error(error, BlockError::malformed_encoding);
            return false;
        }
        if (prefix < 253) {
            value = prefix;
            return true;
        }
        if (prefix == 253) {
            std::uint8_t a = 0, b = 0;
            if (!read_u8(a) || !read_u8(b)) {
                set_error(error, BlockError::malformed_encoding);
                return false;
            }
            value = static_cast<std::uint64_t>(a) |
                    (static_cast<std::uint64_t>(b) << 8U);
            if (value < 253) {
                set_error(error, BlockError::non_canonical_integer);
                return false;
            }
            return true;
        }
        if (prefix == 254) {
            std::uint32_t decoded = 0;
            for (unsigned i = 0; i < 4; ++i) {
                std::uint8_t byte = 0;
                if (!read_u8(byte)) {
                    set_error(error, BlockError::malformed_encoding);
                    return false;
                }
                decoded |= static_cast<std::uint32_t>(byte) << (8U * i);
            }
            value = decoded;
            if (value <= 0xFFFFULL) {
                set_error(error, BlockError::non_canonical_integer);
                return false;
            }
            return true;
        }

        value = 0;
        for (unsigned i = 0; i < 8; ++i) {
            std::uint8_t byte = 0;
            if (!read_u8(byte)) {
                set_error(error, BlockError::malformed_encoding);
                return false;
            }
            value |= static_cast<std::uint64_t>(byte) << (8U * i);
        }
        if (value <= 0xFFFFFFFFULL) {
            set_error(error, BlockError::non_canonical_integer);
            return false;
        }
        return true;
    }

    bool read_u8(std::uint8_t& value) {
        if (position_ >= bytes_.size()) return false;
        value = bytes_[position_++];
        return true;
    }

    bool read_bytes(std::size_t count, std::span<const std::uint8_t>& value) {
        if (count > remaining()) return false;
        value = bytes_.subspan(position_, count);
        position_ += count;
        return true;
    }

    [[nodiscard]] std::size_t remaining() const noexcept {
        return bytes_.size() - position_;
    }
    [[nodiscard]] bool finished() const noexcept {
        return position_ == bytes_.size();
    }

private:
    std::span<const std::uint8_t> bytes_;
    std::size_t position_{0};
};

} // namespace

std::optional<std::vector<std::uint8_t>>
encode_block(const Block& block, BlockError* error) {
    set_error(error, BlockError::none);
    if (validate_block_header_structure(block.header) != HeaderValidationError::none) {
        set_error(error, BlockError::invalid_header);
        return std::nullopt;
    }
    if (block.transactions.empty()) {
        set_error(error, BlockError::empty_transactions);
        return std::nullopt;
    }
    if (block.transactions.size() > kMaximumBlockTransactions) {
        set_error(error, BlockError::too_many_transactions);
        return std::nullopt;
    }

    const auto header_bytes = encode_block_header(block.header);
    std::vector<std::uint8_t> encoded(header_bytes.begin(), header_bytes.end());
    append_compact_size(encoded, block.transactions.size());

    for (const auto& transaction : block.transactions) {
        const auto tx_bytes = encode_transaction(transaction);
        if (!tx_bytes) {
            set_error(error, BlockError::invalid_transaction);
            return std::nullopt;
        }
        if (tx_bytes->size() > kMaximumTransactionSize) {
            set_error(error, BlockError::transaction_too_large);
            return std::nullopt;
        }
        const std::size_t prefix_size =
            tx_bytes->size() < 253 ? 1 :
            tx_bytes->size() <= 0xFFFFU ? 3 :
            tx_bytes->size() <= 0xFFFFFFFFULL ? 5 : 9;
        if (encoded.size() > kMaximumBlockSize ||
            prefix_size > kMaximumBlockSize - encoded.size() ||
            tx_bytes->size() > kMaximumBlockSize - encoded.size() - prefix_size) {
            set_error(error, BlockError::block_too_large);
            return std::nullopt;
        }
        append_compact_size(encoded, tx_bytes->size());
        encoded.insert(encoded.end(), tx_bytes->begin(), tx_bytes->end());
    }
    return encoded;
}

std::optional<Block>
decode_block(std::span<const std::uint8_t> bytes, BlockError* error) {
    set_error(error, BlockError::none);
    if (bytes.size() > kMaximumBlockSize) {
        set_error(error, BlockError::block_too_large);
        return std::nullopt;
    }
    if (bytes.size() < kBlockHeaderSize + 1) {
        set_error(error, BlockError::malformed_encoding);
        return std::nullopt;
    }

    const auto header = decode_block_header(bytes.first(kBlockHeaderSize));
    if (!header ||
        validate_block_header_structure(*header) != HeaderValidationError::none) {
        set_error(error, BlockError::invalid_header);
        return std::nullopt;
    }

    Reader reader(bytes.subspan(kBlockHeaderSize));
    std::uint64_t count = 0;
    if (!reader.read_compact_size(count, error)) return std::nullopt;
    if (count == 0) {
        set_error(error, BlockError::empty_transactions);
        return std::nullopt;
    }
    if (count > kMaximumBlockTransactions) {
        set_error(error, BlockError::too_many_transactions);
        return std::nullopt;
    }

    Block block;
    block.header = *header;
    block.transactions.reserve(static_cast<std::size_t>(count));
    for (std::uint64_t i = 0; i < count; ++i) {
        std::uint64_t tx_size = 0;
        if (!reader.read_compact_size(tx_size, error)) return std::nullopt;
        if (tx_size == 0 || tx_size > kMaximumTransactionSize) {
            set_error(error, BlockError::transaction_too_large);
            return std::nullopt;
        }
        if (tx_size > reader.remaining()) {
            set_error(error, BlockError::malformed_encoding);
            return std::nullopt;
        }

        std::span<const std::uint8_t> tx_bytes;
        if (!reader.read_bytes(static_cast<std::size_t>(tx_size), tx_bytes)) {
            set_error(error, BlockError::malformed_encoding);
            return std::nullopt;
        }
        TransactionError tx_error = TransactionError::none;
        auto transaction = decode_transaction(tx_bytes, &tx_error);
        if (!transaction) {
            set_error(error,
                (tx_error == TransactionError::transaction_too_large ||
                 tx_error == TransactionError::script_too_large)
                    ? BlockError::transaction_too_large
                    : (tx_error == TransactionError::malformed_encoding ||
                       tx_error == TransactionError::trailing_data ||
                       tx_error == TransactionError::non_canonical_integer)
                        ? BlockError::malformed_encoding
                        : BlockError::invalid_transaction);
            return std::nullopt;
        }
        block.transactions.push_back(std::move(*transaction));
    }

    if (!reader.finished()) {
        set_error(error, BlockError::trailing_data);
        return std::nullopt;
    }
    return block;
}

std::optional<Hash256>
compute_block_id(const BlockHeader& header, BlockError* error) {
    set_error(error, BlockError::none);
    if (validate_block_header_structure(header) != HeaderValidationError::none) {
        set_error(error, BlockError::invalid_header);
        return std::nullopt;
    }
    const auto bytes = encode_block_header(header);
    const auto hash = compute_sha256d(bytes);
    if (!hash) {
        set_error(error, BlockError::hash_unavailable);
        return std::nullopt;
    }
    return hash;
}

BlockError validate_block_merkle(const Block& block) {
    if (validate_block_header_structure(block.header) != HeaderValidationError::none)
        return BlockError::invalid_header;
    if (block.transactions.empty()) return BlockError::empty_transactions;
    if (block.transactions.size() > kMaximumBlockTransactions)
        return BlockError::too_many_transactions;

    std::vector<Hash256> transaction_ids;
    transaction_ids.reserve(block.transactions.size());
    std::set<Hash256> unique_ids;
    for (const auto& transaction : block.transactions) {
        const auto txid = compute_transaction_id(transaction);
        if (!txid) return BlockError::hash_unavailable;
        if (!unique_ids.insert(*txid).second)
            return BlockError::duplicate_transaction_id;
        transaction_ids.push_back(*txid);
    }

    const auto merkle = compute_merkle_root(transaction_ids);
    if (!merkle) return BlockError::hash_unavailable;
    if (merkle->mutated) return BlockError::mutated_merkle_tree;
    if (merkle->root != block.header.merkle_root)
        return BlockError::merkle_root_mismatch;
    return BlockError::none;
}

} // namespace arvion::chain
