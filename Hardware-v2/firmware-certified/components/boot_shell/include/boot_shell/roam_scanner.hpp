// uses-cert: stamp-file GOLD 1AE9-A86D-2738-E67E
/// @file
/// The scan of the roaming, bounded in time, never beside another one.
#pragma once

#include <semaphore>
#include <vector>

#include "boot/roam_types.hpp"
#include "boot_shell/esp_values.hpp"
#include "boot_shell/scan_watch.hpp"

namespace boot_shell {

/// The non-blocking scan of the joined network in the Wi-Fi driver.
// uses-cert: stamp GOLD 7358-7C83-7580-E58D
class IEspRoamScanApi : public IScanWatch {
public:
    /// Starts a scan for the joined network and returns at once.
    [[nodiscard]] virtual EspResult<void> start() = 0;

    /// The nodes of a scan that is done; the driver forgets them.
    [[nodiscard]] virtual EspResult<std::vector<boot::ApCandidate>>
    records() = 0;
};

/// Takes the turn of the radio, scans and gives the scan up at the limit.
// uses-cert: stamp GOLD 4451-A538-12A8-32BC
class RoamScanner {
public:
    /// The seam and the turn, shared with every other scan, must outlive it.
    RoamScanner(IEspRoamScanApi& api, std::binary_semaphore& turn) noexcept;

    /// The nodes heard; kEspErrWifiState while the turn is taken,
    /// kEspErrTimeout past limit.
    [[nodiscard]] EspResult<std::vector<boot::ApCandidate>> scan(
        core::Delay<core::ms> limit);

private:
    [[nodiscard]] EspResult<std::vector<boot::ApCandidate>> scanInTurn(
        core::Delay<core::ms> limit);

    IEspRoamScanApi& api_;
    std::binary_semaphore& turn_;
};

}  // namespace boot_shell
