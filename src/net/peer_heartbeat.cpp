#include "arvion/net/peer_heartbeat.hpp"

#include "arvion/net/handshake.hpp"

#include <utility>

namespace arvion::net {

PeerHeartbeat::PeerHeartbeat(std::chrono::milliseconds io_timeout,
                             std::chrono::milliseconds ping_timeout)
    : network_(io_timeout), sessions_(ping_timeout) {}

bool PeerHeartbeat::add_peer(std::string endpoint, TcpSocket&& socket) {
    if (endpoint.empty() || sessions_.contains(endpoint)) return false;
    const auto key = endpoint;
    if (!network_.add_peer(std::move(endpoint), std::move(socket))) return false;
    if (!sessions_.add(key)) {
        (void)network_.remove_peer(key);
        return false;
    }
    return true;
}

bool PeerHeartbeat::remove_peer(const std::string& endpoint) {
    const bool removed_network = network_.remove_peer(endpoint);
    const bool removed_session = sessions_.remove(endpoint);
    return removed_network && removed_session;
}

std::size_t PeerHeartbeat::size() const noexcept {
    return network_.size();
}

std::vector<std::string> PeerHeartbeat::tick(Clock::time_point now) {
    const auto expired = sessions_.timed_out_peers(now);
    for (const auto& endpoint : expired) {
        (void)network_.remove_peer(endpoint);
        (void)sessions_.remove(endpoint);
    }

    for (const auto& endpoint : network_.endpoints()) {
        if (sessions_.has_pending_ping(endpoint)) continue;
        const auto nonce = next_nonce_++;
        if (next_nonce_ == 0) next_nonce_ = 1;
        if (network_.send_to(endpoint, make_ping_message(nonce))) {
            (void)sessions_.begin_ping(endpoint, nonce, now);
        }
    }
    return expired;
}

bool PeerHeartbeat::handle_message(const std::string& endpoint, const Message& message,
                                   Clock::time_point received_at) {
    if (!network_.contains(endpoint) || !sessions_.contains(endpoint)) return false;
    if (message.command == "ping") {
        const auto nonce = parse_ping_message(message);
        return nonce && network_.send_to(endpoint, make_pong_message(*nonce));
    }
    if (message.command == "pong") {
        const auto nonce = parse_pong_message(message);
        return nonce && sessions_.receive_pong(endpoint, *nonce, received_at);
    }
    return false;
}

std::optional<Message> PeerHeartbeat::receive_from(const std::string& endpoint) {
    return network_.receive_from(endpoint);
}

bool PeerHeartbeat::contains(const std::string& endpoint) const {
    return network_.contains(endpoint) && sessions_.contains(endpoint);
}

} // namespace arvion::net
