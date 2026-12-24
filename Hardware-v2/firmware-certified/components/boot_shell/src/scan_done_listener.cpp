// uses-cert: stamp-file GOLD 9627-428E-4EB6-72B8
/// @file
/// Registration and handler of the end of a scan.

#include "boot_shell/scan_done_listener.hpp"

#include "esp_wifi.h"

namespace boot_shell {

// uses-cert: stamp GOLD 0E5A-6D96-3A82-0665
ScanDoneListener::ScanDoneListener(ScanTurn& turn) noexcept : turn_(turn)
{
}

// uses-cert: stamp GOLD 279A-21D3-4C46-71EB
esp_err_t ScanDoneListener::listen()
{
    if (listener_ != nullptr) {
        return ESP_OK;
    }
    return esp_event_handler_instance_register(
        WIFI_EVENT, WIFI_EVENT_SCAN_DONE, &ScanDoneListener::onScanDone,
        this, &listener_);
}

/// Runs on the event loop task; the status is zero for a whole scan.
// uses-cert: stamp GOLD 8B44-026A-88F8-965A
void ScanDoneListener::onScanDone(void* self, esp_event_base_t /*base*/,
                                  std::int32_t /*event*/, void* data)
{
    const auto* done = static_cast<const wifi_event_sta_scan_done_t*>(data);
    static_cast<ScanDoneListener*>(self)->turn_.announceEnd(
        done->status == 0 ? ScanProgress::Done : ScanProgress::Failed);
}

}  // namespace boot_shell
