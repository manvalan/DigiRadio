// uses-cert: stamp-file GOLD 1672-1987-7CAB-BF85
/// @file
/// Seam to the scan of the radio.
#pragma once

#include <expected>
#include <vector>

#include "api/wifi_views.hpp"
#include "core/quantity.hpp"
#include "setup_ap/scan_error.hpp"

namespace setup_ap {

/// The records of a scan, or why there are none.
using ScanRecords =
    std::expected<std::vector<api::WifiNetworkView>, ScanError>;

/// Scans every channel and reports each node heard, as it was heard.
// uses-cert: stamp GOLD A977-232B-724A-1D17
class IScanDriver {
public:
    /// Lets the concrete driver release its resources.
    virtual ~IScanDriver() = default;

    /// One record for each node. It blocks while the radio listens, never
    /// longer than the limit: past it the answer is Timeout.
    [[nodiscard]] virtual ScanRecords scanAll(
        core::Delay<core::ms> limit) = 0;
};

}  // namespace setup_ap
