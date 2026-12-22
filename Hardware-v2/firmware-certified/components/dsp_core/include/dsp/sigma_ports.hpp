// uses-cert: stamp-file GOLD F648-6903-E823-CC18
/// @file
/// Ports to the TCP sockets of the bridge.
#pragma once

#include <chrono>
#include <cstdint>
#include <expected>
#include <memory>
#include <optional>
#include <span>

#include "dsp/byte_count.hpp"
#include "dsp/net_address.hpp"

namespace dsp {

/// Why a socket operation gave nothing.
enum class SocketError : std::uint8_t {
    Listen,
    Accept,
    Receive,
    Send,
    TimedOut,
    Closed,
};

/// One client.
// uses-cert: stamp GOLD 04F7-AF4D-2BA1-5BD8
class ISigmaConnection {
public:
    /// Closes the socket if it is still open.
    virtual ~ISigmaConnection() = default;

    /// Waits at most this long for bytes. TimedOut when none came, Closed
    /// when the client ended the connection.
    [[nodiscard]] virtual std::expected<ByteCount, SocketError> receive(
        std::span<std::uint8_t> out, std::chrono::milliseconds wait) = 0;

    /// Sends all the bytes or fails.
    [[nodiscard]] virtual std::expected<void, SocketError> send(
        std::span<const std::uint8_t> bytes) = 0;

    /// Closes the socket.
    virtual void close() = 0;
};

/// A client that asks to be served.
// uses-cert: stamp GOLD E42A-A922-9E5D-0078
struct SigmaPeer {
    /// Its address.
    Ipv4Address address;
    /// The connection to it.
    std::unique_ptr<ISigmaConnection> connection;
};

/// The listening socket.
// uses-cert: stamp GOLD D4BF-3AC4-1C80-3415
class ISigmaListener {
public:
    /// Closes the socket if it is still open.
    virtual ~ISigmaListener() = default;

    /// Starts to listen on the port.
    [[nodiscard]] virtual std::expected<void, SocketError> open(
        TcpPort port) = 0;

    /// Waits at most this long for a client; nothing when none came.
    [[nodiscard]] virtual std::expected<std::optional<SigmaPeer>,
        SocketError>
    accept(std::chrono::milliseconds wait) = 0;

    /// Stops listening: a later connect is refused by the stack.
    virtual void close() = 0;
};

}  // namespace dsp
