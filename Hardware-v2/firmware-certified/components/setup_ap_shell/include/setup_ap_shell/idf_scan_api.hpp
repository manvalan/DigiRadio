// uses-cert: stamp-file GOLD D4D2-C621-6217-BF90
/// @file
/// The scan of the radio through ESP-IDF. Target only.
#pragma once

#include "boot_shell/scan_done_listener.hpp"
#include "setup_ap_shell/esp_scan_api.hpp"

namespace setup_ap_shell {

/// A scan of every channel whose end arrives as WIFI_EVENT_SCAN_DONE. It
/// changes no mode: it works with the station alone and beside the access
/// point. It must outlive the event loop, since the handler stays.
// uses-cert: stamp GOLD C2A5-4A29-32CF-78C8
class IdfScanApi final : public IEspScanApi {
public:
    /// Uses the listener that every scan shares, which must outlive the seam.
    explicit IdfScanApi(boot_shell::ScanDoneListener& listener) noexcept;

    /// Listens for the end of scans, the first time, and starts one.
    [[nodiscard]] std::expected<void, setup_ap::ScanError> start() override;

    /// Sleeps the calling task.
    void pause(core::Delay<core::ms> step) override;

    /// Stops the radio scan.
    void stop() override;

    /// Frees the list of the driver.
    void forget() override;

    /// The nodes heard, hidden ones excluded by the driver.
    [[nodiscard]] setup_ap::ScanRecords records() override;

private:
    boot_shell::ScanDoneListener& listener_;
};

}  // namespace setup_ap_shell
