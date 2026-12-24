#pragma once

#include <cstddef>
#include <string>
#include <unordered_set>
#include <vector>

namespace arvion::net {

// This is only a local endpoint registry. It does not open sockets,
// discover peers, authenticate them, or prove that an endpoint is reachable.
class PeerManager {
public:
    bool add_peer(const std::string& endpoint);
    bool remove_peer(const std::string& endpoint);
    [[nodiscard]] bool contains(const std::string& endpoint) const;
    [[nodiscard]] std::size_t size() const noexcept;
    [[nodiscard]] std::vector<std::string> peers() const;

private:
    std::unordered_set<std::string> peers_;
};

} // namespace arvion::net
