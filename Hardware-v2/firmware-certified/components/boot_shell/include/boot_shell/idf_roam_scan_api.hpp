// uses-cert: stamp-file GOLD 1795-91CD-E0CF-A6D1
/// @file
/// The scan of the joined network through ESP-IDF. Target only.
#pragma once

#include <vector>

#include "boot_shell/roam_scanner.hpp"
#include "boot_shell/scan_done_listener.hpp"
#include "esp_wifi_types.h"

namespace boot_shell {

/// A scan of every channel for one network name, ended by its event.
// uses-cert: stamp GOLD F4BD-32E7-4A22-8616
class IdfRoamScanApi final : public IEspRoamScanApi {
public:
    /// Uses the listener that every scan shares, which must outlive the seam.
    explicit IdfRoamScanApi(ScanDoneListener& listener) noexcept;

    /// Asks the name of the joined network and starts the scan.
    [[nodiscard]] EspResult<void> start() override;

    /// Sleeps the calling task.
    void pause(core::Delay<core::ms> step) override;

    /// Stops the radio scan.
    void stop() override;

    /// Frees the list of the driver.
    void forget() override;

    /// The nodes heard of the network.
    [[nodiscard]] EspResult<std::vector<boot::ApCandidate>> records()
        override;

private:
    ScanDoneListener& listener_;
    /// Record of the join; it holds the name the scan looks for.
    wifi_ap_record_t joined_{};
};

}  // namespace boot_shell
