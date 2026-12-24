#include "arvion/net/peer_sessions.hpp"

#include <cassert>
#include <chrono>
#include <iostream>

int main() {
    using namespace arvion::net;
    using namespace std::chrono_literals;

    const auto start = PeerSessions::Clock::time_point{};
    PeerSessions peers(5s);

    assert(peers.add("127.0.0.1:9001"));
    assert(peers.add("[::1]:9001"));
    assert(!peers.add("127.0.0.1:9001"));
    assert(!peers.add("bad endpoint"));
    assert(peers.size() == 2);

    assert(peers.begin_ping("127.0.0.1:9001", 42, start));
    assert(!peers.timed_out("127.0.0.1:9001", start + 4999ms));
    assert(peers.timed_out("127.0.0.1:9001", start + 5s));
    assert(!peers.receive_pong("127.0.0.1:9001", 41, start + 5s));
    assert(peers.timed_out("127.0.0.1:9001", start + 5s));
    assert(peers.receive_pong("127.0.0.1:9001", 42, start + 5s));
    assert(!peers.timed_out("127.0.0.1:9001", start + 6s));

    assert(peers.begin_ping("[::1]:9001", 99, start));
    const auto expired = peers.timed_out_peers(start + 5s);
    assert(expired.size() == 1 && expired.front() == "[::1]:9001");
    assert(peers.remove("[::1]:9001"));
    assert(!peers.contains("[::1]:9001"));
    assert(!peers.begin_ping("missing:1", 1, start));

    std::cout << "ARVION v0.7 tests passed\\n";
}
