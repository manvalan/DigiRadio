// uses-cert: stamp-file GOLD BBEF-D36C-4056-F309
/// @file
/// Sole owner of one socket.

#include "sigma_shell/socket_handle.hpp"

#include <sys/select.h>
#include <sys/time.h>
#include <unistd.h>

#include <utility>

namespace sigma_shell {

// uses-cert: stamp GOLD 3476-625B-7B00-4024
SocketHandle::~SocketHandle()
{
    if (isOpen()) {
        ::close(descriptor_);
    }
}

// uses-cert: stamp GOLD EC5B-A87F-D97C-61F7
SocketHandle::SocketHandle(SocketHandle&& other) noexcept
    : descriptor_(std::exchange(other.descriptor_, -1))
{
}

// uses-cert: stamp GOLD B549-0FA3-F595-2176
SocketHandle& SocketHandle::operator=(SocketHandle&& other) noexcept
{
    SocketHandle taken{std::move(other)};
    std::swap(descriptor_, taken.descriptor_);
    return *this;
}

// uses-cert: stamp GOLD B1ED-C1F9-32E7-EF84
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
