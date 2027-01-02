// uses-cert: stamp-file GOLD A23E-E65B-DD76-FBD1
/// @file
/// The window of the maintenance BLE as published for the health card.
#pragma once

#include <cstdint>
#include <mutex>

#include "ble_maint/ble_window.hpp"

namespace ble_maint {

/// The window and its openings, as last published.
// uses-cert: stamp GOLD 050D-3F1B-CA2A-1526
struct WindowReport {
    /// What the window decided.
    WindowDecision decision;
    /// Openings since the boot.
    std::uint32_t cycles;
};

/// Written by the BLE task and read by the HTTP task; both calls hold the
/// mutex, so the state, its reason and the count are always read together.
// uses-cert: stamp GOLD D4F5-651B-D19B-72E6
class BleWindowCell {
public:
    /// Publishes the window.
    void publish(const WindowReport& report);

    /// The window as last published; closed and never opened before that.
    [[nodiscard]] WindowReport shown() const;

private:
    mutable std::mutex mutex_;
    WindowReport report_{
        WindowDecision{WindowState::Closed, BleWindowReason::Stable}, 0};
};

}  // namespace ble_maint
