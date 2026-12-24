// uses-cert: stamp-file GOLD DDC2-79B3-8536-8889
/// @file
/// The listening TCP socket of the bridge.

#include "sigma_shell/lwip_sigma_listener.hpp"

#include <netinet/in.h>
#include <sys/socket.h>

#include <cstring>
#include <memory>
#include <utility>

#include "sigma_shell/lwip_sigma_connection.hpp"
#include "sigma_shell/sigma_shell_constants.hpp"

namespace sigma_shell {

namespace {

/// Every interface of the board, on this port.
// uses-cert: stamp GOLD 3E45-F5B1-6326-88BD
sockaddr_in anyAddress(dsp::TcpPort port)
{
    sockaddr_in address{};
    address.sin_family = AF_INET;
    address.sin_addr.s_addr = htonl(INADDR_ANY);
    address.sin_port = htons(port.number());
    return address;
}

/// Bound and listening; false leaves the socket unusable.
// uses-cert: stamp GOLD 5334-6231-9382-E470
bool startListening(const SocketHandle& socket, dsp::TcpPort port)
{
    const int on = 1;
    ::setsockopt(socket.get(), SOL_SOCKET, SO_REUSEADDR, &on, sizeof(on));
    const sockaddr_in address = anyAddress(port);
    return ::bind(socket.get(), reinterpret_cast<const sockaddr*>(&address),
               sizeof(address)) == 0
        && ::listen(socket.get(), kListenBacklog) == 0;
}

/// The address of the client, whose bytes are in network order.
// uses-cert: stamp GOLD 2732-B780-75EA-2346
dsp::Ipv4Address addressOf(const sockaddr_in& from)
{
    dsp::Ipv4Octets octets{};
    std::memcpy(octets.data(), &from.sin_addr.s_addr, octets.size());
    return dsp::Ipv4Address{octets};
}

}  // namespace

// uses-cert: stamp GOLD F35E-A774-D96E-2674
std::expected<void, dsp::SocketError> LwipSigmaListener::open(
    dsp::TcpPort port)
{
    SocketHandle socket{::socket(AF_INET, SOCK_STREAM, IPPROTO_TCP)};
    if (!socket.isOpen() || !startListening(socket, port)) {
        return std::unexpected(dsp::SocketError::Listen);
    }
    socket_ = std::move(socket);
    return {};
}

std::expected<std::optional<dsp::SigmaPeer>, dsp::SocketError>
// uses-cert: stamp GOLD 64FE-327B-806A-6276
LwipSigmaListener::accept(std::chrono::milliseconds wait)
{
    const Readiness found = socket_.waitReadable(wait);
    if (found == Readiness::TimedOut) {
        return std::nullopt;
    }
    sockaddr_in from{};
    socklen_t size = sizeof(from);
    SocketHandle client{found == Readiness::Ready
        ? ::accept(socket_.get(), reinterpret_cast<sockaddr*>(&from), &size)
        : -1};
    if (!client.isOpen()) {
        return std::unexpected(dsp::SocketError::Accept);
    }
    return dsp::SigmaPeer{addressOf(from),
        std::make_unique<LwipSigmaConnection>(std::move(client))};
}

// uses-cert: stamp GOLD A747-9960-7654-0821
void LwipSigmaListener::close()
{
    socket_ = SocketHandle{};
}

// uses-cert: stamp GOLD D62D-6F53-13AC-73A5
std::optional<dsp::TcpPort> LwipSigmaListener::boundPort() const
{
    sockaddr_in address{};
    socklen_t size = sizeof(address);
    if (!socket_.isOpen()
        || ::getsockname(socket_.get(),
               reinterpret_cast<sockaddr*>(&address), &size) != 0) {
        return std::nullopt;
    }
    return dsp::TcpPort{ntohs(address.sin_port)};
}

}  // namespace sigma_shell
