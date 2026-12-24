#pragma once
#include "arvion/net/message.hpp"
#include <chrono>
#include <cstdint>
#include <optional>
#include <string>
namespace arvion::net {
// Blocking development transport. Connections are unauthenticated.
class TcpSocket {
public:
    TcpSocket() noexcept = default;
    ~TcpSocket();
    TcpSocket(const TcpSocket&) = delete;
    TcpSocket& operator=(const TcpSocket&) = delete;
    TcpSocket(TcpSocket&& other) noexcept;
    TcpSocket& operator=(TcpSocket&& other) noexcept;
    [[nodiscard]] static std::optional<TcpSocket> connect(const std::string& host, std::uint16_t port);
    [[nodiscard]] bool send(const Message& message);
    [[nodiscard]] std::optional<Message> receive();
    // Applies a finite timeout to future receive operations. A receive timeout
    // closes the socket because a partially received frame cannot be resumed safely.
    [[nodiscard]] bool set_receive_timeout(std::chrono::milliseconds timeout) noexcept;
    [[nodiscard]] bool is_open() const noexcept;
    void close() noexcept;
private:
    explicit TcpSocket(std::intptr_t native_handle) noexcept;
    std::intptr_t handle_{-1};
    friend class TcpListener;
};
class TcpListener {
public:
    TcpListener() noexcept = default;
    ~TcpListener();
    TcpListener(const TcpListener&) = delete;
    TcpListener& operator=(const TcpListener&) = delete;
    TcpListener(TcpListener&& other) noexcept;
    TcpListener& operator=(TcpListener&& other) noexcept;
    [[nodiscard]] static std::optional<TcpListener> listen(std::uint16_t port, const std::string& bind_address = "127.0.0.1");
    [[nodiscard]] std::optional<TcpSocket> accept();
    [[nodiscard]] std::uint16_t local_port() const noexcept;
    void close() noexcept;
private:
    explicit TcpListener(std::intptr_t native_handle, std::uint16_t port) noexcept;
    std::intptr_t handle_{-1};
    std::uint16_t port_{0};
};
} // namespace arvion::net
