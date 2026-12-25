// uses-cert: stamp-file GOLD A680-4F59-67FD-339A
/// @file
/// The scan of the joined network through ESP-IDF. Target only.
#pragma once

#include <string_view>
#include <vector>

#include "boot_shell/roam_scanner.hpp"
#include "boot_shell/scan_done_listener.hpp"
#include "esp_wifi_types.h"

namespace boot_shell {

/// A scan of every channel for one network name, ended by its event.
// uses-cert: stamp GOLD 11F8-C597-DF55-1285
class IdfRoamScanApi final : public IEspRoamScanApi {
public:
    /// Uses the listener that every scan shares, which must outlive the seam.
    explicit IdfRoamScanApi(ScanDoneListener& listener) noexcept;

    /// Asks the name of the joined network and starts the scan.
    [[nodiscard]] EspResult<void> start() override;

    /// Starts a scan for the network of this name.
    [[nodiscard]] EspResult<void> startNamed(std::string_view ssid) override;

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
    /// Puts the name where the scan reads it.
    void keepName(std::string_view ssid) noexcept;

    /// Listens for the end and scans for the name the record holds.
    [[nodiscard]] EspResult<void> scanForName();

    ScanDoneListener& listener_;
    /// Holds the name the scan looks for: the record of the join, or the
    /// name asked.
    wifi_ap_record_t joined_{};
};

}  // namespace boot_shell
