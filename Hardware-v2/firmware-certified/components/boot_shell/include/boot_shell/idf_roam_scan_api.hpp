// uses-cert: stamp-file GOLD 08CF-93E3-76FA-CC18
/// @file
/// The scan of the joined network through ESP-IDF. Target only.
#pragma once

#include <vector>

#include "boot_shell/roam_scanner.hpp"
#include "boot_shell/scan_done_listener.hpp"
#include "esp_wifi_types.h"

namespace boot_shell {

/// A scan of every channel for one network name, ended by its event.
// uses-cert: stamp GOLD A6B3-A8E6-93EC-C386
class IdfRoamScanApi final : public IEspRoamScanApi {
public:
    /// Asks the name of the joined network and starts the scan.
    [[nodiscard]] EspResult<void> start() override;

    /// What the last event said.
    [[nodiscard]] ScanProgress progress() const override;

    /// Sleeps the calling task.
    void pause(core::Delay<core::ms> step) override;

    /// Stops the radio scan and frees the list.
    void stop() override;

    /// The nodes heard of the network.
    [[nodiscard]] EspResult<std::vector<boot::ApCandidate>> records()
        override;

private:
    ScanDoneListener listener_;
    /// Record of the join; it holds the name the scan looks for.
    wifi_ap_record_t joined_{};
};

}  // namespace boot_shell
