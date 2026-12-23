// uses-cert: stamp-file GOLD 7D4F-7938-4A3A-8851
/// @file
/// Seam to the scan of the radio.
#pragma once

#include <expected>
#include <vector>

#include "api/wifi_views.hpp"
#include "setup_ap/scan_error.hpp"

namespace setup_ap {

/// The records of a scan, or why there are none.
using ScanRecords =
    std::expected<std::vector<api::WifiNetworkView>, ScanError>;

/// Scans every channel and reports each node heard, as it was heard.
// uses-cert: stamp GOLD 0F09-8C07-B0F4-762A
class IScanDriver {
public:
    /// Lets the concrete driver release its resources.
    virtual ~IScanDriver() = default;

    /// One record for each node. It blocks while the radio listens.
    [[nodiscard]] virtual ScanRecords scanAll() = 0;
};

}  // namespace setup_ap
