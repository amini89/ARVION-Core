#include "arvion/mempool/mempool.hpp"

#include <utility>

namespace arvion::mempool {

Mempool::Mempool(std::size_t max_bytes) : max_bytes_(max_bytes) {}

bool Mempool::add(std::string txid, std::vector<unsigned char> serialized_tx) {
    if (txid.empty() || serialized_tx.empty() || transactions_.contains(txid)) return false;
    if (serialized_tx.size() > max_bytes_ - bytes_used_) return false;
    bytes_used_ += serialized_tx.size();
    transactions_.emplace(std::move(txid), std::move(serialized_tx));
    return true;
}

bool Mempool::remove(const std::string& txid) {
    const auto it = transactions_.find(txid);
    if (it == transactions_.end()) return false;
    bytes_used_ -= it->second.size();
    transactions_.erase(it);
    return true;
}

bool Mempool::contains(const std::string& txid) const {
    return transactions_.contains(txid);
}

std::size_t Mempool::size() const noexcept {
    return transactions_.size();
}

std::size_t Mempool::bytes_used() const noexcept {
    return bytes_used_;
}

} // namespace arvion::mempool
