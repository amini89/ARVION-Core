#include "arvion/net/peer_sessions.hpp"

#include <algorithm>

namespace arvion::net {
namespace {
constexpr std::size_t kMaxSessions = 64;
constexpr std::size_t kMaxEndpointLength = 255;

bool valid_endpoint(const std::string& endpoint) {
    return !endpoint.empty() && endpoint.size() <= kMaxEndpointLength &&
           endpoint.find_first_of("\r\n\t ") == std::string::npos;
}
} // namespace

PeerSessions::PeerSessions(std::chrono::milliseconds timeout)
    : ping_timeout_(timeout.count() > 0 ? timeout : std::chrono::seconds(30)) {}

bool PeerSessions::add(const std::string& endpoint) {
    if (!valid_endpoint(endpoint) || sessions_.size() >= kMaxSessions) return false;
    return sessions_.emplace(endpoint, Session{}).second;
}

bool PeerSessions::remove(const std::string& endpoint) {
    return sessions_.erase(endpoint) == 1;
}

bool PeerSessions::contains(const std::string& endpoint) const {
    return sessions_.contains(endpoint);
}

bool PeerSessions::has_pending_ping(const std::string& endpoint) const {
    const auto it = sessions_.find(endpoint);
    return it != sessions_.end() && it->second.pending_nonce.has_value();
}

std::size_t PeerSessions::size() const noexcept {
    return sessions_.size();
}

bool PeerSessions::begin_ping(const std::string& endpoint, std::uint64_t nonce,
                              Clock::time_point sent_at) {
    const auto it = sessions_.find(endpoint);
    if (it == sessions_.end()) return false;
    it->second.pending_nonce = nonce;
    it->second.ping_sent_at = sent_at;
    return true;
}

bool PeerSessions::receive_pong(const std::string& endpoint, std::uint64_t nonce,
                                Clock::time_point) {
    const auto it = sessions_.find(endpoint);
    if (it == sessions_.end() || !it->second.pending_nonce ||
        *it->second.pending_nonce != nonce) return false;
    it->second.pending_nonce.reset();
    return true;
}

bool PeerSessions::timed_out(const std::string& endpoint, Clock::time_point now) const {
    const auto it = sessions_.find(endpoint);
    return it != sessions_.end() && it->second.pending_nonce.has_value() &&
           now - it->second.ping_sent_at >= ping_timeout_;
}

std::vector<std::string> PeerSessions::timed_out_peers(Clock::time_point now) const {
    std::vector<std::string> result;
    for (const auto& [endpoint, session] : sessions_) {
        if (session.pending_nonce && now - session.ping_sent_at >= ping_timeout_)
            result.push_back(endpoint);
    }
    std::sort(result.begin(), result.end());
    return result;
}

} // namespace arvion::net
