// uses-cert: stamp-file GOLD 66E9-A93D-B2F8-24AF
/// @file
/// The scan of the radio through ESP-IDF. Target only.
#pragma once

#include <atomic>
#include <cstdint>

#include "esp_event.h"
#include "setup_ap_shell/esp_scan_api.hpp"

namespace setup_ap_shell {

/// A scan of every channel whose end arrives as WIFI_EVENT_SCAN_DONE. It
/// changes no mode: it works with the station alone and beside the access
/// point. It must outlive the event loop, since the handler stays.
// uses-cert: stamp GOLD DC6E-8922-42BA-5DA1
class IdfScanApi final : public IEspScanApi {
public:
    /// Listens for the end of scans, the first time, and starts one.
    [[nodiscard]] std::expected<void, setup_ap::ScanError> start() override;

    /// What the last event said.
    [[nodiscard]] ScanProgress progress() const override;

    /// Sleeps the calling task.
    void pause(core::Delay<core::ms> step) override;

    /// Stops the radio scan and frees the list.
    void stop() override;

    /// The nodes heard, hidden ones excluded by the driver.
    [[nodiscard]] setup_ap::ScanRecords records() override;

private:
    static void onScanDone(void* self, esp_event_base_t base,
                           std::int32_t event, void* data);
    [[nodiscard]] esp_err_t listenOnce();

    std::atomic<ScanProgress> progress_{ScanProgress::Running};
    esp_event_handler_instance_t listener_{nullptr};
};

}  // namespace setup_ap_shell
