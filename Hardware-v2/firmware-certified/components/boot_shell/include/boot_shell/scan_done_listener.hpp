// uses-cert: stamp-file GOLD C261-A3DD-79DD-00D4
/// @file
/// The end of a non-blocking scan, as ESP-IDF announces it. Target only.
#pragma once

#include <atomic>
#include <cstdint>

#include "boot_shell/scan_watch.hpp"
#include "esp_event.h"

namespace boot_shell {

/// Follows WIFI_EVENT_SCAN_DONE. It must outlive the event loop, since the
/// handler stays.
// uses-cert: stamp GOLD 8F7F-A344-E763-A190
class ScanDoneListener {
public:
    /// Listens, the first time, and expects the end of the next scan.
    [[nodiscard]] esp_err_t arm();

    /// What the last event said.
    [[nodiscard]] ScanProgress progress() const;

private:
    static void onScanDone(void* self, esp_event_base_t base,
                           std::int32_t event, void* data);
    [[nodiscard]] esp_err_t listenOnce();

    std::atomic<ScanProgress> progress_{ScanProgress::Running};
    esp_event_handler_instance_t listener_{nullptr};
};

}  // namespace boot_shell
