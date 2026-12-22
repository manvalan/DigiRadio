// uses-cert: stamp-file GOLD F119-5AE2-4EBD-CFDF
/// @file
/// State of the Wi-Fi, published by the Wi-Fi task and read by the tasks that
/// report the health.
#pragma once

#include <mutex>
#include <optional>

#include "boot/credential_origin.hpp"
#include "boot/roam_types.hpp"

namespace boot {

/// What the Wi-Fi task last published.
// uses-cert: stamp GOLD 3555-F36F-A1BC-745B
struct WifiStatus {
    /// What the roaming did so far.
    RoamStats roaming{0, std::nullopt};
    /// Store of the credentials last given to the driver.
    CredentialOrigin origin = CredentialOrigin::Production;
};

/// The status, written by the Wi-Fi task and read by the HTTP and BLE tasks.
/// A lock guards it: the value is too large for an atomic.
// uses-cert: stamp GOLD A8AF-CE6C-1596-725C
class WifiStatusCell {
public:
    /// Starts with no move and no failure.
    WifiStatusCell() noexcept = default;

    /// Publishes what the roaming did so far.
    void publishRoaming(const RoamStats& roaming) noexcept;

    /// Publishes where the credentials given to the driver come from.
    void publishOrigin(CredentialOrigin origin) noexcept;

    /// A copy of the status last published.
    [[nodiscard]] WifiStatus read() const noexcept;

private:
    mutable std::mutex mutex_;
    WifiStatus status_{};
};

}  // namespace boot
