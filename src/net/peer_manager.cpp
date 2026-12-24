#include "arvion/net/peer_manager.hpp"

#include <algorithm>

namespace arvion::net {
namespace {
constexpr std::size_t kMaxPeers = 256;
constexpr std::size_t kMaxEndpointLength = 255;

bool valid_endpoint(const std::string& endpoint) {
    return !endpoint.empty() && endpoint.size() <= kMaxEndpointLength &&
           endpoint.find_first_of("\r\n\t ") == std::string::npos;
}
} // namespace

bool PeerManager::add_peer(const std::string& endpoint) {
    if (!valid_endpoint(endpoint) || peers_.size() >= kMaxPeers) return false;
    return peers_.insert(endpoint).second;
}

bool PeerManager::remove_peer(const std::string& endpoint) {
    return peers_.erase(endpoint) == 1;
}

bool PeerManager::contains(const std::string& endpoint) const {
    return peers_.contains(endpoint);
}

std::size_t PeerManager::size() const noexcept {
    return peers_.size();
}

std::vector<std::string> PeerManager::peers() const {
    std::vector<std::string> result(peers_.begin(), peers_.end());
    std::sort(result.begin(), result.end());
    return result;
}

} // namespace arvion::net
