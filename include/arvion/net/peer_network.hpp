#pragma once

#include "arvion/net/tcp.hpp"

#include <chrono>
#include <cstddef>
#include <string>
#include <unordered_map>
#include <vector>

namespace arvion::net {

// Owns established TCP connections for a small synchronous P2P event loop.
// This class does not create threads or perform peer discovery/authentication.
class PeerNetwork {
public:
    static constexpr std::size_t kMaxPeers = 64;

    explicit PeerNetwork(std::chrono::milliseconds io_timeout = std::chrono::seconds(5));

    [[nodiscard]] bool add_peer(std::string endpoint, TcpSocket&& socket);
    [[nodiscard]] bool remove_peer(const std::string& endpoint);
    [[nodiscard]] bool contains(const std::string& endpoint) const;
    [[nodiscard]] std::size_t size() const noexcept;
    [[nodiscard]] std::vector<std::string> endpoints() const;

    // Sends one framed message to every connected peer. False means at least
    // one send failed; failed peers remain registered until explicitly removed.
    [[nodiscard]] bool broadcast(const Message& message);
    [[nodiscard]] bool send_to(const std::string& endpoint, const Message& message);
    [[nodiscard]] std::optional<Message> receive_from(const std::string& endpoint);

private:
    std::chrono::milliseconds io_timeout_;
    std::unordered_map<std::string, TcpSocket> peers_;
};

} // namespace arvion::net
