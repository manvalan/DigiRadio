// uses-cert: stamp-file GOLD ACF6-362B-7E51-4469
/// @file
/// The scan of the radio through ESP-IDF. Target only.
#pragma once

#include "setup_ap/scan_driver.hpp"

namespace setup_ap_shell {

/// A blocking scan of every channel. It changes no mode: it works with the
/// station alone and beside the access point.
// uses-cert: stamp GOLD EAE1-81BD-CA48-0AED
class IdfScanDriver final : public setup_ap::IScanDriver {
public:
    /// The nodes heard, hidden ones excluded by the driver.
    [[nodiscard]] setup_ap::ScanRecords scanAll() override;
};

}  // namespace setup_ap_shell
