// uses-cert: stamp-file GOLD 7EE5-D0D4-7722-BF42
/// @file
/// Sole owner of one socket.

#include "sigma_shell/socket_handle.hpp"

#include <sys/select.h>
#include <sys/time.h>
#include <unistd.h>

#include <utility>

namespace sigma_shell {

// uses-cert: stamp GOLD D70A-C4CC-C480-FDF3
SocketHandle::~SocketHandle()
{
    if (isOpen()) {
        ::close(descriptor_);
    }
}

// uses-cert: stamp GOLD 67CD-DE05-1452-EF7B
SocketHandle::SocketHandle(SocketHandle&& other) noexcept
    : descriptor_(std::exchange(other.descriptor_, -1))
{
}

// uses-cert: stamp GOLD 178D-13BC-E70A-4A3B
SocketHandle& SocketHandle::operator=(SocketHandle&& other) noexcept
{
    SocketHandle taken{std::move(other)};
    std::swap(descriptor_, taken.descriptor_);
    return *this;
}

// uses-cert: stamp GOLD 9CDD-CD34-EE49-33EF
Readiness SocketHandle::waitReadable(std::chrono::milliseconds wait) const
{
    if (!isOpen()) {
        return Readiness::Broken;
    }
    fd_set sockets;
    FD_ZERO(&sockets);
    FD_SET(descriptor_, &sockets);
    const auto whole = std::chrono::duration_cast<std::chrono::seconds>(wait);
    timeval limit{};
    limit.tv_sec = whole.count();
    limit.tv_usec = std::chrono::microseconds{wait - whole}.count();
    const int found =
        ::select(descriptor_ + 1, &sockets, nullptr, nullptr, &limit);
    if (found < 0) {
        return Readiness::Broken;
    }
    return found == 0 ? Readiness::TimedOut : Readiness::Ready;
}

}  // namespace sigma_shell
