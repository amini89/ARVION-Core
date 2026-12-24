#pragma once

#include "arvion/net/peer_network.hpp"
#include "arvion/net/peer_sessions.hpp"

#include <chrono>
#include <cstdint>
#include <optional>
#include <string>
#include <vector>

namespace arvion::net {

// Synchronous heartbeat coordinator. The caller drives tick() and receives
// socket messages, then passes them to handle_message(). No background thread.
class PeerHeartbeat {
public:
    using Clock = PeerSessions::Clock;

    explicit PeerHeartbeat(std::chrono::milliseconds io_timeout = std::chrono::seconds(5),
                           std::chrono::milliseconds ping_timeout = std::chrono::seconds(30));

    [[nodiscard]] bool add_peer(std::string endpoint, TcpSocket&& socket);
    [[nodiscard]] bool remove_peer(const std::string& endpoint);
    [[nodiscard]] std::size_t size() const noexcept;

    // Sends a PING to each peer without an outstanding PING. Expired peers are
    // removed from both the transport and session registry. Returns removals.
    [[nodiscard]] std::vector<std::string> tick(Clock::time_point now = Clock::now());

    // Processes a received PING (sends PONG) or PONG (acknowledges matching nonce).
    [[nodiscard]] bool handle_message(const std::string& endpoint, const Message& message,
                                      Clock::time_point received_at = Clock::now());
    [[nodiscard]] std::optional<Message> receive_from(const std::string& endpoint);
    [[nodiscard]] bool contains(const std::string& endpoint) const;

private:
    PeerNetwork network_;
    PeerSessions sessions_;
    std::uint64_t next_nonce_{1};
};

} // namespace arvion::net
