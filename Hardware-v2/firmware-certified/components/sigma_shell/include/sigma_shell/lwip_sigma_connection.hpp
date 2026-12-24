// uses-cert: stamp-file GOLD 70F7-956A-9D76-5308
/// @file
/// One client over a TCP socket of lwIP (BSD sockets).
#pragma once

#include "dsp/sigma_ports.hpp"
#include "sigma_shell/socket_handle.hpp"

namespace sigma_shell {

/// Sends without delay and gives up a send after kSendTimeout.
// uses-cert: stamp GOLD 672E-5941-8E4C-79D3
class LwipSigmaConnection final : public dsp::ISigmaConnection {
public:
    /// Takes the connected socket and sets it up.
    explicit LwipSigmaConnection(SocketHandle socket) noexcept;

    /// See dsp::ISigmaConnection::receive.
    [[nodiscard]] std::expected<dsp::ByteCount, dsp::SocketError> receive(
        std::span<std::uint8_t> out,
        std::chrono::milliseconds wait) override;

    /// See dsp::ISigmaConnection::send.
    [[nodiscard]] std::expected<void, dsp::SocketError> send(
        std::span<const std::uint8_t> bytes) override;

    /// Closes the socket.
    void close() override;

private:
    SocketHandle socket_;
};

}  // namespace sigma_shell
