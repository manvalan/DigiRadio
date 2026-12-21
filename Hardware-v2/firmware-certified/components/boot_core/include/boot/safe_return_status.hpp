// uses-cert: stamp-file GOLD 24A9-DB56-7A1C-1F31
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
};

/// The status, written by the main and confirm tasks and read by the HTTP
/// task.
// uses-cert: stamp GOLD FC1E-EFC6-D484-E07B
class SafeReturnStatusCell {
public:
    /// Starts at NotFailed: nothing has been asked yet.
    SafeReturnStatusCell() noexcept = default;

    /// Publishes what a request gave.
    void set(SafeReturnStatus status) noexcept;

    /// The status last published.
    [[nodiscard]] SafeReturnStatus get() const noexcept;

private:
    std::atomic<SafeReturnStatus> status_{SafeReturnStatus::NotFailed};
};

}  // namespace boot
