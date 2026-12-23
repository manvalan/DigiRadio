// uses-cert: stamp-file GOLD B497-5CDE-B8F8-18EA
/// @file
/// Registration and handler of the end of a scan.

#include "boot_shell/scan_done_listener.hpp"

#include "esp_wifi.h"

namespace boot_shell {

// uses-cert: stamp GOLD 16C8-5057-19AD-C629
ScanDoneListener::ScanDoneListener(ScanTurn& turn) noexcept : turn_(turn)
{
}

// uses-cert: stamp GOLD D314-24FD-5C78-9C44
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
// uses-cert: stamp GOLD 97B9-49B1-A667-3F33
void ScanDoneListener::onScanDone(void* self, esp_event_base_t /*base*/,
                                  std::int32_t /*event*/, void* data)
{
    const auto* done = static_cast<const wifi_event_sta_scan_done_t*>(data);
    static_cast<ScanDoneListener*>(self)->turn_.announceEnd(
        done->status == 0 ? ScanProgress::Done : ScanProgress::Failed);
}

}  // namespace boot_shell
