#include "arvion/mempool/mempool.hpp"
#include "arvion/net/message.hpp"
#include "arvion/net/peer_manager.hpp"

#include <cassert>
#include <cstdint>
#include <iostream>
#include <vector>

int main() {
    using arvion::net::Message;

    // P2P frame round-trip.
    const Message original{"ping", {0x01, 0x02, 0x03}};
    const auto encoded = arvion::net::encode_message(original);
    assert(encoded.has_value());
    const auto decoded = arvion::net::decode_message(*encoded);
    assert(decoded.has_value());
    assert(decoded->command == original.command);
    assert(decoded->payload == original.payload);

    // Reject corrupted frames.
    auto corrupted = *encoded;
    corrupted.back() ^= 0xFFU;
    assert(!arvion::net::decode_message(corrupted).has_value());

    // Reject wrong network magic and oversized/truncated frames.
    auto wrong_magic = *encoded;
    wrong_magic[0] ^= 0x01U;
    assert(!arvion::net::decode_message(wrong_magic).has_value());
    assert(!arvion::net::decode_message(std::vector<std::uint8_t>{0x41, 0x52}).has_value());

    // Peer registry rejects duplicates and malformed endpoints.
    arvion::net::PeerManager peers;
    assert(peers.add_peer("127.0.0.1:18444"));
    assert(!peers.add_peer("127.0.0.1:18444"));
    assert(!peers.add_peer("bad endpoint"));
    assert(peers.contains("127.0.0.1:18444"));
    assert(peers.remove_peer("127.0.0.1:18444"));
    assert(!peers.contains("127.0.0.1:18444"));

    // Mempool rejects duplicate IDs and enforces a byte budget.
    arvion::mempool::Mempool pool(4);
    assert(pool.add("tx-a", {0x01, 0x02}));
    assert(!pool.add("tx-a", {0x03}));
    assert(!pool.add("tx-b", {0x01, 0x02, 0x03}));
    assert(pool.bytes_used() == 2);
    assert(pool.remove("tx-a"));
    assert(pool.bytes_used() == 0);

    std::cout << "ARVION v0.5 tests passed\n";
    return 0;
}
