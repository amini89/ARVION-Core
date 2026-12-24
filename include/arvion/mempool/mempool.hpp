#pragma once

#include <cstddef>
#include <string>
#include <unordered_map>
#include <vector>

namespace arvion::mempool {

// Prototype container only. Consensus/UTXO/signature validation must happen
// before admission; this class does not validate transaction contents.
class Mempool {
public:
    explicit Mempool(std::size_t max_bytes = 16U * 1024U * 1024U);

    bool add(std::string txid, std::vector<unsigned char> serialized_tx);
    bool remove(const std::string& txid);
    [[nodiscard]] bool contains(const std::string& txid) const;
    [[nodiscard]] std::size_t size() const noexcept;
    [[nodiscard]] std::size_t bytes_used() const noexcept;

private:
    std::size_t max_bytes_;
    std::size_t bytes_used_{0};
    std::unordered_map<std::string, std::vector<unsigned char>> transactions_;
};

} // namespace arvion::mempool
