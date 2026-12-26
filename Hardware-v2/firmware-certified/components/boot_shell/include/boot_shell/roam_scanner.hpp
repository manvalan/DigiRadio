// uses-cert: stamp-file GOLD 2A38-A73D-ADB5-1DB0
/// @file
/// The scan of the roaming, bounded in time, never beside another one.
#pragma once

#include <string_view>
#include <vector>

#include "boot/roam_types.hpp"
#include "boot_shell/esp_values.hpp"
#include "boot_shell/scan_turn.hpp"
#include "boot_shell/scan_watch.hpp"

namespace boot_shell {

/// The non-blocking scan of the joined network in the Wi-Fi driver.
// uses-cert: stamp GOLD D1F0-FA6B-9C50-8052
class IEspRoamScanApi : public IScanWatch {
public:
    /// Starts a scan for the joined network and returns at once.
    [[nodiscard]] virtual EspResult<void> start() = 0;

    /// Starts a scan for the network of this name and returns at once.
    [[nodiscard]] virtual EspResult<void> startNamed(
        std::string_view ssid) = 0;

    /// The nodes of a scan that is done; the driver forgets them.
    [[nodiscard]] virtual EspResult<std::vector<boot::ApCandidate>>
    records() = 0;
};

/// Takes the turn of the radio, scans and gives the scan up at the limit.
// uses-cert: stamp GOLD 1D41-DE59-6A6A-710A
class RoamScanner {
public:
    /// The seam and the turn, shared with every other scan, must outlive it.
    RoamScanner(IEspRoamScanApi& api, ScanTurn& turn) noexcept;

    /// The nodes heard; kEspErrWifiState while the turn is taken,
    /// kEspErrTimeout past limit.
    [[nodiscard]] EspResult<std::vector<boot::ApCandidate>> scan(
        core::Delay<core::ms> limit);

    /// The same for the network of this name, joined or not.
    [[nodiscard]] EspResult<std::vector<boot::ApCandidate>> scanNamed(
        std::string_view ssid, core::Delay<core::ms> limit);

private:
    /// Waits for the scan of the turn, when it started, and reads it.
    [[nodiscard]] EspResult<std::vector<boot::ApCandidate>> finish(
        TurnNumber number, const EspResult<void>& started,
        core::Delay<core::ms> limit);

    IEspRoamScanApi& api_;
    ScanTurn& turn_;
};

}  // namespace boot_shell
