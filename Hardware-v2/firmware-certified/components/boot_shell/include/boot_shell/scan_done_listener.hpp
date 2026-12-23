// uses-cert: stamp-file GOLD A592-837F-9907-E0DA
/// @file
/// The end of a non-blocking scan, as ESP-IDF announces it, and the turn of
/// the radio that it feeds. Target only.
#pragma once

#include <cstdint>

#include "boot_shell/scan_turn.hpp"
#include "esp_event.h"

namespace boot_shell {

/// Tells the turn of each WIFI_EVENT_SCAN_DONE. One listener serves every
/// scan, so that each end is counted once. It must outlive the event loop,
/// since the handler stays.
// uses-cert: stamp GOLD 942C-EA28-A057-3B6D
class ScanDoneListener {
public:
    /// Feeds the turn, which must outlive the listener.
    explicit ScanDoneListener(ScanTurn& turn) noexcept;

    /// Registers the handler, the first time. Called in a turn only.
    [[nodiscard]] esp_err_t listen();

private:
    static void onScanDone(void* self, esp_event_base_t base,
                           std::int32_t event, void* data);

    ScanTurn& turn_;
    esp_event_handler_instance_t listener_{nullptr};
};

/// The turn of the radio together with the listener that feeds it: what
/// every user of the radio scan shares.
// uses-cert: stamp GOLD E319-E2EB-5955-CF55
struct SharedScan {
    /// Whose turn it is.
    ScanTurn turn;
    /// Announces the ends to the turn.
    ScanDoneListener done{turn};
};

}  // namespace boot_shell
