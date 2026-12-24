#include "arvion/net/tcp.hpp"
#include <cassert>
#include <chrono>
#include <iostream>
#include <thread>

int main() {
    using namespace arvion::net;
    using namespace std::chrono_literals;
    auto listener = TcpListener::listen(0);
    assert(listener);
    const auto port = listener->local_port();
    assert(port != 0);
    std::thread server([&] {
        auto peer = listener->accept();
        assert(peer);
        std::this_thread::sleep_for(300ms);
        (void)peer->send(Message{"later", {}});
    });
    auto client = TcpSocket::connect("127.0.0.1", port);
    assert(client);
    assert(!client->set_io_timeout(0ms));
    assert(!client->set_io_timeout(24h + 1ms));
    assert(client->set_io_timeout(100ms));
    const auto started = std::chrono::steady_clock::now();
    const auto message = client->receive();
    const auto elapsed = std::chrono::steady_clock::now() - started;
    assert(!message);
    assert(elapsed >= 50ms);
    assert(elapsed < 250ms);
    server.join();
    std::cout << "ARVION v0.8 socket timeout tests passed\n";
}
