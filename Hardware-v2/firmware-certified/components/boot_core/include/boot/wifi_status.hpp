// uses-cert: stamp-file GOLD 3B96-DF58-28E9-5A9F
/// @file
/// State of the Wi-Fi, published by the Wi-Fi task and read by the tasks that
/// report the health.
#pragma once

#include <mutex>
#include <optional>

#include "boot/roam_types.hpp"

namespace boot {

/// What the Wi-Fi task last published.
// uses-cert: stamp GOLD BE30-C8FB-3DD1-17CF
struct WifiStatus {
    /// What the roaming did so far.
    RoamStats roaming{0, std::nullopt};
};

/// The status, written by the Wi-Fi task and read by the HTTP and BLE tasks.
/// A lock guards it: the value is too large for an atomic.
// uses-cert: stamp GOLD 3FE0-24F1-71D3-3EA4
class WifiStatusCell {
public:
    /// Starts with no move and no failure.
    WifiStatusCell() noexcept = default;

    /// Publishes what the roaming did so far.
    void publishRoaming(const RoamStats& roaming) noexcept;

    /// A copy of the status last published.
    [[nodiscard]] WifiStatus read() const noexcept;

private:
    mutable std::mutex mutex_;
    WifiStatus status_{};
};

}  // namespace boot
