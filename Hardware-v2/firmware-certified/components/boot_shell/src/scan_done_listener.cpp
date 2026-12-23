// uses-cert: stamp-file GOLD AED1-4F4C-7477-1396
/// @file
/// Registration and handler of the end of a scan.

#include "boot_shell/scan_done_listener.hpp"

#include "esp_wifi.h"

namespace boot_shell {

// uses-cert: stamp GOLD 45FC-ACC6-A335-1296
esp_err_t ScanDoneListener::arm()
{
    if (const esp_err_t code = listenOnce(); code != ESP_OK) {
        return code;
    }
    progress_ = ScanProgress::Running;
    return ESP_OK;
}

// uses-cert: stamp GOLD FD5B-9073-1654-1AC5
ScanProgress ScanDoneListener::progress() const { return progress_; }

/// Runs on the event loop task; the status is zero for a whole scan.
// uses-cert: stamp GOLD 3142-3C5D-3B80-8868
void ScanDoneListener::onScanDone(void* self, esp_event_base_t /*base*/,
                                  std::int32_t /*event*/, void* data)
{
    const auto* done = static_cast<const wifi_event_sta_scan_done_t*>(data);
    static_cast<ScanDoneListener*>(self)->progress_ =
        done->status == 0 ? ScanProgress::Done : ScanProgress::Failed;
}

// uses-cert: stamp GOLD 3537-3777-44DF-4AAB
esp_err_t ScanDoneListener::listenOnce()
{
    if (listener_ != nullptr) {
        return ESP_OK;
    }
    return esp_event_handler_instance_register(
        WIFI_EVENT, WIFI_EVENT_SCAN_DONE, &ScanDoneListener::onScanDone,
        this, &listener_);
}

}  // namespace boot_shell
