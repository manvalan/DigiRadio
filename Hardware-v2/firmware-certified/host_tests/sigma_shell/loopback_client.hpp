// uses-cert: stamp-file GOLD 6802-CC9C-A5DA-CBF9
/// @file
/// A TCP client on the loopback interface, for the socket tests.
#pragma once

#include <netinet/in.h>
#include <sys/socket.h>

#include <cstdint>
#include <span>
#include <vector>

#include "dsp/net_address.hpp"
#include "loopback_constants.hpp"
#include "sigma_shell/socket_handle.hpp"

namespace sigma_shell::test {

/// Connects, sends and reads like SigmaStudio+.
// uses-cert: stamp GOLD AD7F-A0C4-61D8-534F
class LoopbackClient {
public:
    /// Tries to connect to the port; see connected().
    // uses-cert: stamp GOLD EF52-1A04-581F-7701
    explicit LoopbackClient(dsp::TcpPort port)
        : socket_(::socket(AF_INET, SOCK_STREAM, IPPROTO_TCP))
    {
        sockaddr_in address{};
        address.sin_family = AF_INET;
        address.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
        address.sin_port = htons(port.number());
        connected_ = ::connect(socket_.get(),
            reinterpret_cast<const sockaddr*>(&address),
            sizeof(address)) == 0;
    }

    /// True when the server took the connection.
    // uses-cert: stamp GOLD A2D5-E65F-B8CC-695A
    [[nodiscard]] bool connected() const { return connected_; }

    /// Sends the bytes.
    // uses-cert: stamp GOLD 09E8-3CBD-B9DE-F3BF
    void send(std::span<const std::uint8_t> bytes)
    {
        ::send(socket_.get(), bytes.data(), bytes.size(), MSG_NOSIGNAL);
    }

    /// Waits for exactly this many bytes; fewer when the server ends.
    // uses-cert: stamp GOLD 4DFC-D82A-AE58-C164
    [[nodiscard]] std::vector<std::uint8_t> receive(std::size_t count)
    {
        std::vector<std::uint8_t> bytes(count);
        const auto got =
            ::recv(socket_.get(), bytes.data(), count, MSG_WAITALL);
        bytes.resize(got > 0 ? static_cast<std::size_t>(got) : 0);
        return bytes;
    }

    /// Ends the connection.
    // uses-cert: stamp GOLD 5FC5-C7F0-44CA-F79A
    void close() { socket_ = SocketHandle{}; }

private:
    SocketHandle socket_;
    bool connected_ = false;
};

}  // namespace sigma_shell::test
