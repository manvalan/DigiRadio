// uses-cert: stamp-file GOLD CF80-90A0-02A8-A662
/// @file
/// Sole owner of one socket, and the wait for it to have something.
#pragma once

#include <chrono>

namespace sigma_shell {

/// What a wait on a socket found.
enum class Readiness { Ready, TimedOut, Broken };

/// Closes its socket when it goes.
// uses-cert: stamp GOLD C4AB-06E2-0296-3CE4
class SocketHandle {
public:
    /// Holds no socket.
    SocketHandle() noexcept = default;

    /// Owns this descriptor; a negative one means no socket.
    // uses-cert: stamp GOLD CE47-9AE8-32D8-1806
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
    // uses-cert: stamp GOLD E963-7B93-8C0D-9049
    [[nodiscard]] bool isOpen() const noexcept { return descriptor_ >= 0; }

    /// The descriptor for the socket calls.
    // uses-cert: stamp GOLD A5BB-1EB7-EB75-FEF9
    [[nodiscard]] int get() const noexcept { return descriptor_; }

    /// Waits at most this long for bytes or a client.
    [[nodiscard]] Readiness waitReadable(
        std::chrono::milliseconds wait) const;

private:
    int descriptor_ = -1;
};

}  // namespace sigma_shell
