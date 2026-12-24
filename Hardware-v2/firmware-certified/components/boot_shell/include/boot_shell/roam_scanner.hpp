// uses-cert: stamp-file GOLD BA24-9B76-0143-B6AC
/// @file
/// The scan of the roaming, bounded in time, never beside another one.
#pragma once

#include <vector>

#include "boot/roam_types.hpp"
#include "boot_shell/esp_values.hpp"
#include "boot_shell/scan_turn.hpp"
#include "boot_shell/scan_watch.hpp"

namespace boot_shell {

/// The non-blocking scan of the joined network in the Wi-Fi driver.
// uses-cert: stamp GOLD 0829-1ABA-9844-4390
class IEspRoamScanApi : public IScanWatch {
public:
    /// Starts a scan for the joined network and returns at once.
    [[nodiscard]] virtual EspResult<void> start() = 0;

    /// The nodes of a scan that is done; the driver forgets them.
    [[nodiscard]] virtual EspResult<std::vector<boot::ApCandidate>>
    records() = 0;
};

/// Takes the turn of the radio, scans and gives the scan up at the limit.
// uses-cert: stamp GOLD D98E-EA5E-91E6-3838
class RoamScanner {
public:
    /// The seam and the turn, shared with every other scan, must outlive it.
    RoamScanner(IEspRoamScanApi& api, ScanTurn& turn) noexcept;

    /// The nodes heard; kEspErrWifiState while the turn is taken,
    /// kEspErrTimeout past limit.
    [[nodiscard]] EspResult<std::vector<boot::ApCandidate>> scan(
        core::Delay<core::ms> limit);

private:
    [[nodiscard]] EspResult<std::vector<boot::ApCandidate>> scanInTurn(
        TurnNumber number, core::Delay<core::ms> limit);

    IEspRoamScanApi& api_;
    ScanTurn& turn_;
};

}  // namespace boot_shell
