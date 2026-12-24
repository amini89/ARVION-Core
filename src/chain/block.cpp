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

void write_u32_le(std::uint8_t* out, std::uint32_t value) noexcept {
    for (unsigned i = 0; i < 4; ++i)
        out[i] = static_cast<std::uint8_t>(value >> (8U * i));
}

void write_u64_le(std::uint8_t* out, std::uint64_t value) noexcept {
    for (unsigned i = 0; i < 8; ++i)
        out[i] = static_cast<std::uint8_t>(value >> (8U * i));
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

std::optional<Block>
make_genesis_block(std::span<const std::uint8_t> founder_locking_script,
                   std::uint64_t timestamp,
                   std::uint64_t nonce,
                   BlockError* error) {
    set_error(error, BlockError::none);
    AuthorizationError authorization_error = AuthorizationError::none;
    if (timestamp == 0 ||
        !validate_locking_script(founder_locking_script, &authorization_error)) {
        set_error(error, BlockError::invalid_genesis);
        return std::nullopt;
    }

    Block genesis;
    genesis.header.version = kBlockHeaderVersion;
    genesis.header.height = 0;
    genesis.header.timestamp = timestamp;
    genesis.header.nonce = nonce;
    genesis.header.compact_target = 0; // Reserved until PoW target rules are specified.

    Transaction founder_coinbase;
    founder_coinbase.inputs.push_back(TransactionInput{
        Hash256{}, std::numeric_limits<std::uint32_t>::max(),
        coinbase_height_commitment(0),
        std::numeric_limits<std::uint32_t>::max()});
    founder_coinbase.outputs.push_back(TransactionOutput{
        arvion::consensus::kProposedFounderAllocation,
        std::vector<std::uint8_t>(founder_locking_script.begin(),
                                  founder_locking_script.end())});
    genesis.transactions.push_back(std::move(founder_coinbase));

    const auto txid = compute_transaction_id(genesis.transactions.front());
    if (!txid) {
        set_error(error, BlockError::hash_unavailable);
        return std::nullopt;
    }
    const auto merkle = compute_merkle_root(std::span<const Hash256>(&*txid, 1));
    if (!merkle || merkle->mutated) {
        set_error(error, BlockError::hash_unavailable);
        return std::nullopt;
    }
    genesis.header.merkle_root = merkle->root;
    return genesis;
}

std::optional<Hash256>
compute_kawpow_header_hash(const BlockHeader& header, BlockError* error) {
    set_error(error, BlockError::none);
    if (validate_block_header_structure(header) != HeaderValidationError::none) {
        set_error(error, BlockError::invalid_header);
        return std::nullopt;
    }

    // Field order follows the KAWPOW input convention: version, previous hash,
    // Merkle root, time, compact target, height. Nonce and mix hash are excluded.
    std::array<std::uint8_t, 88> preimage{};
    write_u32_le(preimage.data(), header.version);
    std::copy(header.previous_block_hash.begin(), header.previous_block_hash.end(),
              preimage.begin() + 4);
    std::copy(header.merkle_root.begin(), header.merkle_root.end(),
              preimage.begin() + 36);
    write_u64_le(preimage.data() + 68, header.timestamp);
    write_u32_le(preimage.data() + 76, header.compact_target);
    write_u64_le(preimage.data() + 80, header.height);

    const auto hash = compute_sha256d(preimage);
    if (!hash) {
        set_error(error, BlockError::hash_unavailable);
        return std::nullopt;
    }
    return hash;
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

std::vector<std::uint8_t>
coinbase_height_commitment(std::uint64_t height) {
    std::vector<std::uint8_t> bytes(8);
    for (unsigned i = 0; i < 8; ++i)
        bytes[i] = static_cast<std::uint8_t>(height >> (8U * i));
    return bytes;
}

bool is_coinbase_transaction(const Transaction& transaction) noexcept {
    if (transaction.inputs.size() != 1) return false;
    const auto& input = transaction.inputs.front();
    return is_zero_hash(input.previous_transaction_id) &&
           input.previous_output_index == std::numeric_limits<std::uint32_t>::max();
}

BlockError validate_block_coinbase(const Block& block) {
    if (validate_block_header_structure(block.header) != HeaderValidationError::none)
        return BlockError::invalid_header;
    if (block.transactions.empty()) return BlockError::empty_transactions;
    if (block.transactions.size() > kMaximumBlockTransactions)
        return BlockError::too_many_transactions;
    for (const auto& transaction : block.transactions) {
        if (!encode_transaction(transaction)) return BlockError::invalid_transaction;
    }

    const auto& coinbase = block.transactions.front();
    if (!is_coinbase_transaction(coinbase)) {
        for (std::size_t i = 1; i < block.transactions.size(); ++i) {
            if (is_coinbase_transaction(block.transactions[i]) &&
                block.transactions[i].inputs.front().unlocking_script ==
                    coinbase_height_commitment(block.header.height)) {
                return BlockError::coinbase_not_first;
            }
        }
        return BlockError::invalid_coinbase;
    }

    const auto& input = coinbase.inputs.front();
    if (input.sequence != std::numeric_limits<std::uint32_t>::max() ||
        input.unlocking_script != coinbase_height_commitment(block.header.height)) {
        return BlockError::coinbase_height_mismatch;
    }

    std::uint64_t coinbase_total = 0;
    for (const auto& output : coinbase.outputs) {
        AuthorizationError auth_error = AuthorizationError::none;
        if (output.value > kMaximumMoney ||
            !validate_locking_script(output.locking_script, &auth_error)) {
            return BlockError::invalid_coinbase;
        }
        if (coinbase_total > kMaximumMoney - output.value)
            return BlockError::money_range;
        coinbase_total += output.value;
    }

    for (std::size_t i = 1; i < block.transactions.size(); ++i) {
        const auto& normal_transaction = block.transactions[i];
        if (is_coinbase_transaction(normal_transaction) &&
            normal_transaction.inputs.front().unlocking_script ==
                coinbase_height_commitment(block.header.height)) {
            return BlockError::coinbase_not_first;
        }
        for (const auto& normal_input : normal_transaction.inputs) {
            if (is_zero_hash(normal_input.previous_transaction_id) &&
                normal_input.previous_output_index ==
                    std::numeric_limits<std::uint32_t>::max()) {
                return BlockError::null_prevout_in_regular_transaction;
            }
        }
    }
    return BlockError::none;
}

BlockError validate_coinbase_reward(const Block& block,
                                    std::uint64_t total_fees) {
    const auto coinbase_status = validate_block_coinbase(block);
    if (coinbase_status != BlockError::none) return coinbase_status;
    if (total_fees > kMaximumMoney) return BlockError::money_range;

    std::uint64_t coinbase_total = 0;
    for (const auto& output : block.transactions.front().outputs) {
        if (output.value > kMaximumMoney ||
            coinbase_total > kMaximumMoney - output.value) {
            return BlockError::money_range;
        }
        coinbase_total += output.value;
    }

    if (block.header.height == 0) {
        if (block.transactions.size() != 1 || total_fees != 0 ||
            coinbase_total != arvion::consensus::kProposedFounderAllocation) {
            return BlockError::invalid_genesis;
        }
        return BlockError::none;
    }

    const auto subsidy = arvion::consensus::block_subsidy(block.header.height);
    if (total_fees > kMaximumMoney - subsidy) return BlockError::money_range;
    if (coinbase_total > subsidy + total_fees)
        return BlockError::coinbase_reward_exceeded;
    return BlockError::none;
}

} // namespace arvion::chain
