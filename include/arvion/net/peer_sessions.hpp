#pragma once

#include <chrono>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <string>
#include <unordered_map>
#include <vector>

namespace arvion::net {

// Tracks heartbeat state only; socket I/O and peer authentication are separate.
class PeerSessions {
public:
    using Clock = std::chrono::steady_clock;

    explicit PeerSessions(std::chrono::milliseconds ping_timeout = std::chrono::seconds(30));

    [[nodiscard]] bool add(const std::string& endpoint);
    [[nodiscard]] bool remove(const std::string& endpoint);
    [[nodiscard]] bool contains(const std::string& endpoint) const;
    [[nodiscard]] bool has_pending_ping(const std::string& endpoint) const;
    [[nodiscard]] std::size_t size() const noexcept;

    // Starts/replaces the outstanding ping for a known peer.
    [[nodiscard]] bool begin_ping(const std::string& endpoint, std::uint64_t nonce,
                                  Clock::time_point sent_at = Clock::now());
    // A pong is accepted only when its nonce matches the outstanding ping.
    [[nodiscard]] bool receive_pong(const std::string& endpoint, std::uint64_t nonce,
                                    Clock::time_point received_at = Clock::now());
    [[nodiscard]] bool timed_out(const std::string& endpoint,
                                 Clock::time_point now = Clock::now()) const;
    [[nodiscard]] std::vector<std::string> timed_out_peers(
        Clock::time_point now = Clock::now()) const;

private:
    struct Session {
        std::optional<std::uint64_t> pending_nonce;
        Clock::time_point ping_sent_at{};
    };

    std::chrono::milliseconds ping_timeout_;
    std::unordered_map<std::string, Session> sessions_;
};

} // namespace arvion::net
