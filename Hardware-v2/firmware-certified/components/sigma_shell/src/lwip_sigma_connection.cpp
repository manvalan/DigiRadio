// uses-cert: stamp-file GOLD A20E-8A29-A8A8-B614
/// @file
/// One client over a TCP socket.

#include "sigma_shell/lwip_sigma_connection.hpp"

#include <netinet/in.h>
#include <netinet/tcp.h>
#include <sys/socket.h>
#include <sys/time.h>

#include <utility>

#include "sigma_shell/sigma_shell_constants.hpp"

namespace sigma_shell {

// uses-cert: stamp GOLD 888E-40A1-490C-02FF
LwipSigmaConnection::LwipSigmaConnection(SocketHandle socket) noexcept
    : socket_(std::move(socket))
{
    const int on = 1;
    ::setsockopt(socket_.get(), IPPROTO_TCP, TCP_NODELAY, &on, sizeof(on));
    timeval limit{};
    limit.tv_sec = kSendTimeout.count();
    ::setsockopt(
        socket_.get(), SOL_SOCKET, SO_SNDTIMEO, &limit, sizeof(limit));
}

// uses-cert: stamp GOLD D87B-D97C-E3AD-FEB4
std::expected<dsp::ByteCount, dsp::SocketError> LwipSigmaConnection::receive(
    std::span<std::uint8_t> out, std::chrono::milliseconds wait)
{
    const Readiness found = socket_.waitReadable(wait);
    if (found == Readiness::TimedOut) {
        return std::unexpected(dsp::SocketError::TimedOut);
    }
    if (found == Readiness::Broken) {
        return std::unexpected(dsp::SocketError::Receive);
    }
    const auto got = ::recv(socket_.get(), out.data(), out.size(), 0);
    if (got <= 0) {
        return std::unexpected(got == 0 ? dsp::SocketError::Closed
                                        : dsp::SocketError::Receive);
    }
    return dsp::ByteCount{static_cast<std::size_t>(got)};
}

// uses-cert: stamp GOLD 7ACD-4BEA-ED2F-CDB8
std::expected<void, dsp::SocketError> LwipSigmaConnection::send(
    std::span<const std::uint8_t> bytes)
{
    while (!bytes.empty()) {
        const auto sent = ::send(
            socket_.get(), bytes.data(), bytes.size(), MSG_NOSIGNAL);
        if (sent <= 0) {
            return std::unexpected(dsp::SocketError::Send);
        }
        bytes = bytes.subspan(static_cast<std::size_t>(sent));
    }
    return {};
}

// uses-cert: stamp GOLD 4ED3-CC0B-C001-6997
void LwipSigmaConnection::close()
{
    socket_ = SocketHandle{};
}

}  // namespace sigma_shell
