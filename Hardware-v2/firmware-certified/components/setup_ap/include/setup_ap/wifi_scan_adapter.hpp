// uses-cert: stamp-file GOLD F8C5-2649-A031-299E
/// @file
/// The list of networks, given to the scan route.
#pragma once

#include <expected>

#include "api/wifi_scan.hpp"
#include "boot/wifi_roaming.hpp"
#include "setup_ap/scan_driver.hpp"

namespace setup_ap {

/// Scans and ranks; refuses while a firmware update is being received.
// uses-cert: stamp GOLD 7B9D-073A-4EA7-36A6
class WifiScanAdapter : public api::IWifiScan {
public:
    /// The driver and the state of the update must outlive the adapter.
    WifiScanAdapter(IScanDriver& driver,
                    const boot::IOtaState& update) noexcept;

    /// The ranked networks, within the deadline of the route and never
    /// past kScanTimeLimit.
    [[nodiscard]] std::expected<api::WifiScanReport, api::PortFailure> scan(
        core::Delay<core::ms> deadline) override;

private:
    IScanDriver& driver_;
    const boot::IOtaState& update_;
};

}  // namespace setup_ap
