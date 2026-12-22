// uses-cert: stamp-file GOLD FF05-F080-0529-29FF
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
// uses-cert: stamp GOLD 50A0-E0A7-E93D-94A4
class LoopbackClient {
public:
    /// Tries to connect to the port; see connected().
    // uses-cert: stamp GOLD 9733-6C3A-55F1-B9F1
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
    // uses-cert: stamp GOLD 5FB2-BC8F-9279-D9E9
    [[nodiscard]] bool connected() const { return connected_; }

    /// Sends the bytes.
    // uses-cert: stamp GOLD B9A8-E24D-230A-C5DD
    void send(std::span<const std::uint8_t> bytes)
    {
        ::send(socket_.get(), bytes.data(), bytes.size(), MSG_NOSIGNAL);
    }

    /// Waits for exactly this many bytes; fewer when the server ends.
    // uses-cert: stamp GOLD 947A-F420-BCED-A8D2
    [[nodiscard]] std::vector<std::uint8_t> receive(std::size_t count)
    {
        std::vector<std::uint8_t> bytes(count);
        const auto got =
            ::recv(socket_.get(), bytes.data(), count, MSG_WAITALL);
        bytes.resize(got > 0 ? static_cast<std::size_t>(got) : 0);
        return bytes;
    }

    /// Ends the connection.
    // uses-cert: stamp GOLD E0A8-D30D-1646-819E
    void close() { socket_ = SocketHandle{}; }

private:
    SocketHandle socket_;
    bool connected_ = false;
};

}  // namespace sigma_shell::test
