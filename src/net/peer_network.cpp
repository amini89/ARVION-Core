#include "arvion/net/peer_network.hpp"

#include <algorithm>
#include <utility>

namespace arvion::net {
namespace {
bool valid_endpoint(const std::string& endpoint) {
    return !endpoint.empty() && endpoint.size() <= 255 &&
           endpoint.find_first_of("\\r\\n\\t ") == std::string::npos;
}
} // namespace

PeerNetwork::PeerNetwork(std::chrono::milliseconds timeout)
    : io_timeout_(timeout.count() >= 1 && timeout <= std::chrono::hours(24)
                      ? timeout
                      : std::chrono::seconds(5)) {}

bool PeerNetwork::add_peer(std::string endpoint, TcpSocket&& socket) {
    if (!valid_endpoint(endpoint) || !socket.is_open() ||
        peers_.size() >= kMaxPeers || peers_.contains(endpoint)) return false;
    if (!socket.set_io_timeout(io_timeout_)) return false;
    return peers_.emplace(std::move(endpoint), std::move(socket)).second;
}

bool PeerNetwork::remove_peer(const std::string& endpoint) {
    return peers_.erase(endpoint) == 1;
}

bool PeerNetwork::contains(const std::string& endpoint) const {
    return peers_.contains(endpoint);
}

std::size_t PeerNetwork::size() const noexcept {
    return peers_.size();
}

std::vector<std::string> PeerNetwork::endpoints() const {
    std::vector<std::string> result;
    result.reserve(peers_.size());
    for (const auto& [endpoint, socket] : peers_) {
        (void)socket;
        result.push_back(endpoint);
    }
    std::sort(result.begin(), result.end());
    return result;
}

bool PeerNetwork::broadcast(const Message& message) {
    bool success = true;
    for (auto& [endpoint, socket] : peers_) {
        (void)endpoint;
        if (!socket.send(message)) success = false;
    }
    return success;
}

bool PeerNetwork::send_to(const std::string& endpoint, const Message& message) {
    const auto it = peers_.find(endpoint);
    return it != peers_.end() && it->second.send(message);
}

std::optional<Message> PeerNetwork::receive_from(const std::string& endpoint) {
    const auto it = peers_.find(endpoint);
    if (it == peers_.end()) return std::nullopt;
    return it->second.receive();
}

} // namespace arvion::net
