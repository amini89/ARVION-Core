#include "arvion/net/peer_heartbeat.hpp"

#include "arvion/net/handshake.hpp"

#include <cassert>
#include <chrono>
#include <iostream>
#include <thread>

int main() {
    using namespace arvion::net;
    using namespace std::chrono_literals;

    const auto start = PeerSessions::Clock::time_point{};
    auto listener = TcpListener::listen(0);
    assert(listener && listener->local_port() != 0);

    std::thread remote([&] {
        auto socket = listener->accept();
        assert(socket && socket->set_io_timeout(2s));
        auto ping = socket->receive();
        assert(ping && parse_ping_message(*ping));
        const auto nonce = parse_ping_message(*ping);
        assert(socket->send(make_pong_message(*nonce)));
        auto second_ping = socket->receive();
        assert(second_ping && parse_ping_message(*second_ping));
    });

    PeerHeartbeat heartbeat(2s, 5s);
    auto socket = TcpSocket::connect("127.0.0.1", listener->local_port());
    assert(socket);
    assert(heartbeat.add_peer("127.0.0.1:peer", std::move(*socket)));
    assert(heartbeat.size() == 1);

    assert(heartbeat.tick(start).empty());
    auto pong = heartbeat.receive_from("127.0.0.1:peer");
    assert(pong && heartbeat.handle_message("127.0.0.1:peer", *pong, start + 1ms));
    // A matching PONG clears the outstanding ping, so the next tick sends a
    // fresh heartbeat. The remote consumes it but deliberately does not reply.
    assert(heartbeat.tick(start + 2ms).empty());
    remote.join();
    const auto removed = heartbeat.tick(start + 5s + 2ms);
    assert(removed.size() == 1 && removed.front() == "127.0.0.1:peer");
    assert(!heartbeat.contains("127.0.0.1:peer"));
    assert(heartbeat.size() == 0);

    std::cout << "ARVION v0.10 heartbeat integration tests passed\n";
}
