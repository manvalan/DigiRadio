// uses-cert: stamp-file GOLD 6517-9C0A-DDC6-7A84
/// @file
/// Whether the network stack started, shared between the start that asks for
/// it and the health card that shows it.
#pragma once

#include <atomic>
#include <cstdint>

namespace boot {

/// What the start of the network stack gave.
enum class NetworkStackStatus : std::uint8_t {
    /// The stack started, or was not asked to start yet.
    Started,
    /// The stack failed to start.
    Failed,
};

/// The status, written by the main task and read by the HTTP task.
// uses-cert: stamp GOLD 59BB-F646-1D98-ADE2
class NetworkStackStatusCell {
public:
    /// Starts at Started: nothing has failed before the start.
    NetworkStackStatusCell() noexcept = default;

    /// Publishes what the start of the stack gave.
    void set(NetworkStackStatus status) noexcept;

    /// The status last published.
    [[nodiscard]] NetworkStackStatus get() const noexcept;

private:
    std::atomic<NetworkStackStatus> status_{NetworkStackStatus::Started};
};

}  // namespace boot
