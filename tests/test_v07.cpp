#include "arvion/net/tcp.hpp"
#include <cassert>
#include <chrono>
#include <iostream>
#include <thread>

int main() {
    using namespace arvion::net;
    auto listener = TcpListener::listen(0);
    assert(listener);
    const auto port = listener->local_port();
    assert(port != 0);

    bool timeout_configured = false;
    bool timed_out_and_closed = false;
    std::thread server([&] {
        auto peer = listener->accept();
        assert(peer);
        timeout_configured = peer->set_receive_timeout(std::chrono::milliseconds(150));
        assert(timeout_configured);
        const auto message = peer->receive();
        timed_out_and_closed = !message && !peer->is_open();
    });

    auto client = TcpSocket::connect("127.0.0.1", port);
    assert(client);
    server.join();

    assert(timeout_configured);
    assert(timed_out_and_closed);
    std::cout << "ARVION v0.7 timeout tests passed\n";
}
