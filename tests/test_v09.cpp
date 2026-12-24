#include "arvion/net/peer_network.hpp"

#include <array>
#include <cassert>
#include <chrono>
#include <iostream>
#include <thread>
#include <vector>

int main() {
    using namespace arvion::net;
    using namespace std::chrono_literals;

    auto listener = TcpListener::listen(0);
    assert(listener && listener->local_port() != 0);

    constexpr std::size_t peer_count = 3;
    std::array<bool, peer_count> received{};
    std::thread server([&] {
        std::vector<TcpSocket> peers;
        peers.reserve(peer_count);
        for (std::size_t i = 0; i < peer_count; ++i) {
            auto accepted = listener->accept();
            assert(accepted);
            assert(accepted->set_io_timeout(2s));
            peers.push_back(std::move(*accepted));
        }
        // Verify individual routing, then verify one-to-many broadcast.
        for (std::size_t i = 0; i < peer_count; ++i) {
            auto direct = peers[i].receive();
            assert(direct && direct->command == "direct");
            assert(direct->payload == std::vector<std::uint8_t>{static_cast<std::uint8_t>(i)});
        }
        for (std::size_t i = 0; i < peer_count; ++i) {
            auto fanout = peers[i].receive();
            assert(fanout && fanout->command == "fanout");
            assert(fanout->payload == std::vector<std::uint8_t>{9});
            received[i] = true;
            assert(peers[i].send(Message{"reply", {static_cast<std::uint8_t>(i)}}));
        }
    });

    PeerNetwork network(2s);
    for (std::size_t i = 0; i < peer_count; ++i) {
        auto socket = TcpSocket::connect("127.0.0.1", listener->local_port());
        assert(socket);
        assert(network.add_peer("127.0.0.1:" + std::to_string(i + 1), std::move(*socket)));
    }
    assert(network.size() == peer_count);
    assert(!network.add_peer("127.0.0.1:1", TcpSocket{}));
    assert(network.endpoints().size() == peer_count);

    for (std::size_t i = 0; i < peer_count; ++i) {
        assert(network.send_to("127.0.0.1:" + std::to_string(i + 1),
                               Message{"direct", {static_cast<std::uint8_t>(i)}}));
    }
    assert(network.broadcast(Message{"fanout", {9}}));

    server.join();
    for (std::size_t i = 0; i < peer_count; ++i) {
        auto reply = network.receive_from("127.0.0.1:" + std::to_string(i + 1));
        assert(reply && reply->command == "reply");
        assert(reply->payload == std::vector<std::uint8_t>{static_cast<std::uint8_t>(i)});
        assert(received[i]);
    }
    assert(network.remove_peer("127.0.0.1:2"));
    assert(!network.contains("127.0.0.1:2"));
    assert(network.size() == peer_count - 1);

    std::cout << "ARVION v0.9 multi-peer network tests passed\n";
}
