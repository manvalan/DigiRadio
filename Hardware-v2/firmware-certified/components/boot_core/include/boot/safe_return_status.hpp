// uses-cert: stamp-file GOLD 6A3E-6148-8871-5F7F
/// @file
/// Whether a return to the safe image failed, shared between the start that
/// asks for it and the health card that shows it.
#pragma once

#include <atomic>
#include <cstdint>

namespace boot {

/// What the requests to go back to the safe image gave.
enum class SafeReturnStatus : std::uint8_t {
    /// No request failed, or none was made.
    NotFailed,
    /// The safe image could not be found or activated.
    Failed,
    /// The guard or a failed boot needs the safe image and it cannot be had:
    /// the board stays up, confirms nothing and never restarts by itself.
    MinimalMode,
    /// The stack is down and there is no safe image to leave for: the board
    /// stays and retries the stack.
    SafeMissing,
};

/// The status, written by the main and confirm tasks and read by the HTTP
/// task.
// uses-cert: stamp GOLD 9216-BAF4-D090-62BB
class SafeReturnStatusCell {
public:
    /// Starts at NotFailed: nothing has been asked yet.
    SafeReturnStatusCell() noexcept = default;

    /// Publishes what a request gave.
    void set(SafeReturnStatus status) noexcept;

    /// Takes SafeMissing back to NotFailed, once the stack is up; any other
    /// status stays.
    void clearSafeMissing() noexcept;

    /// The status last published.
    [[nodiscard]] SafeReturnStatus get() const noexcept;

private:
    std::atomic<SafeReturnStatus> status_{SafeReturnStatus::NotFailed};
};

}  // namespace boot
