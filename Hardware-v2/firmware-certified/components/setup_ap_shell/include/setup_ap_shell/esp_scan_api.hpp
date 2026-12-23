// uses-cert: stamp-file GOLD 0944-A4CE-47FB-B59B
/// @file
/// Seam over the ESP-IDF calls of the non-blocking scan.
#pragma once

#include <expected>

#include "boot_shell/scan_watch.hpp"
#include "setup_ap/scan_driver.hpp"

namespace setup_ap_shell {

using boot_shell::ScanProgress;

/// The scan side of the Wi-Fi driver; the decisions live in the class that
/// uses it.
// uses-cert: stamp GOLD 0FE0-C53A-8578-1CA6
class IEspScanApi : public boot_shell::IScanWatch {
public:
    /// Starts a scan of every channel and returns at once.
    [[nodiscard]] virtual std::expected<void, setup_ap::ScanError>
    start() = 0;

    /// The records of a scan that is done; the driver forgets them.
    [[nodiscard]] virtual setup_ap::ScanRecords records() = 0;
};

}  // namespace setup_ap_shell
