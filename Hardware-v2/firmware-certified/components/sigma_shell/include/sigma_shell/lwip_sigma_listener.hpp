// uses-cert: stamp-file GOLD F3DA-43AA-5D4B-7B26
/// @file
/// The listening TCP socket of the bridge (BSD sockets of lwIP).
#pragma once

#include <optional>

#include "dsp/sigma_ports.hpp"
#include "sigma_shell/socket_handle.hpp"

namespace sigma_shell {

/// No socket exists until open(), nor after close().
// uses-cert: stamp GOLD D508-3D84-0BA7-6DDD
class LwipSigmaListener final : public dsp::ISigmaListener {
public:
    /// Listens on every interface; port 0 lets the stack choose one.
    [[nodiscard]] std::expected<void, dsp::SocketError> open(
        dsp::TcpPort port) override;

    /// See dsp::ISigmaListener::accept.
    [[nodiscard]] std::expected<std::optional<dsp::SigmaPeer>,
        dsp::SocketError>
    accept(std::chrono::milliseconds wait) override;

    /// Closes the socket.
    void close() override;

    /// The port it listens on; nothing while closed.
    [[nodiscard]] std::optional<dsp::TcpPort> boundPort() const;

private:
    SocketHandle socket_;
};

}  // namespace sigma_shell
