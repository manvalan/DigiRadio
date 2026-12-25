// uses-cert: stamp-file GOLD 49B1-592A-6CB1-0AC0
/// @file
/// State of the Wi-Fi, published by the Wi-Fi task and read by the tasks that
/// report the health.
#pragma once

#include <mutex>
#include <optional>

#include "boot/roam_types.hpp"
#include "boot/saved_network.hpp"

namespace boot {

/// What the Wi-Fi task last published.
// uses-cert: stamp GOLD 99D0-E31B-D90D-8484
struct WifiStatus {
    /// What the roaming did so far.
    RoamStats roaming{0, std::nullopt};
    /// Where the joined network is stored; empty without an address.
    std::optional<CredentialOrigin> origin{};
};

/// The status, written by the Wi-Fi task and read by the HTTP and BLE tasks.
/// A lock guards it: the value is too large for an atomic.
// uses-cert: stamp GOLD B2FC-39D5-B500-B44E
class WifiStatusCell {
public:
    /// Starts with no move and no failure.
    WifiStatusCell() noexcept = default;

    /// Publishes what the roaming did so far.
    void publishRoaming(const RoamStats& roaming) noexcept;

    /// Publishes where the joined network is stored.
    void publishOrigin(std::optional<CredentialOrigin> origin) noexcept;

    /// A copy of the status last published.
    [[nodiscard]] WifiStatus read() const noexcept;

private:
    mutable std::mutex mutex_;
    WifiStatus status_{};
};

}  // namespace boot
