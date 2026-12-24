// uses-cert: stamp-file GOLD 032A-D716-7FB6-0FF6
/// @file
/// Read-only view of whether the board is about to reboot.
#pragma once

#include <cstdint>

namespace boot {

/// Whether a restart has been asked for and not yet happened.
enum class RestartPending : std::uint8_t {
    /// Nothing is going to reboot the board.
    No,
    /// The board is about to reboot: nothing new may start.
    Yes,
};

/// What whoever starts something asks first.
// uses-cert: stamp GOLD 03EC-0628-A6F6-894F
class IRestartPending {
public:
    /// Lets the concrete view release its resources.
    virtual ~IRestartPending() = default;

    /// Yes from the moment a restart is asked for.
    [[nodiscard]] virtual RestartPending pending() const noexcept = 0;

protected:
    /// Only concrete views are built; a view is not copied.
    IRestartPending() = default;
    IRestartPending(const IRestartPending&) = delete;
    IRestartPending& operator=(const IRestartPending&) = delete;
};

}  // namespace boot
