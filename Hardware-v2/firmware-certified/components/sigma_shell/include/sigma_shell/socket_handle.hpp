// uses-cert: stamp-file GOLD 0D90-1731-6462-F547
/// @file
/// Sole owner of one socket, and the wait for it to have something.
#pragma once

#include <chrono>

namespace sigma_shell {

/// What a wait on a socket found.
enum class Readiness { Ready, TimedOut, Broken };

/// Closes its socket when it goes.
// uses-cert: stamp GOLD 8567-A04B-3A78-840C
class SocketHandle {
public:
    /// Holds no socket.
    SocketHandle() noexcept = default;

    /// Owns this descriptor; a negative one means no socket.
    // uses-cert: stamp GOLD 6B1F-4214-4872-6E0B
    explicit SocketHandle(int descriptor) noexcept
        : descriptor_(descriptor) {}

    /// Closes the socket.
    ~SocketHandle();

    /// Takes the socket of the other, which holds none afterwards.
    SocketHandle(SocketHandle&& other) noexcept;

    /// Closes the socket held and takes the other's.
    SocketHandle& operator=(SocketHandle&& other) noexcept;

    SocketHandle(const SocketHandle&) = delete;
    SocketHandle& operator=(const SocketHandle&) = delete;

    /// True while it holds a socket.
    // uses-cert: stamp GOLD E9FA-C04F-30A8-7BF3
    [[nodiscard]] bool isOpen() const noexcept { return descriptor_ >= 0; }

    /// The descriptor for the socket calls.
    // uses-cert: stamp GOLD 02EA-D8A7-B99E-8AE6
    [[nodiscard]] int get() const noexcept { return descriptor_; }

    /// Waits at most this long for bytes or a client.
    [[nodiscard]] Readiness waitReadable(
        std::chrono::milliseconds wait) const;

private:
    int descriptor_ = -1;
};

}  // namespace sigma_shell
