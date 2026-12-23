// uses-cert: stamp-file GOLD 8D03-B4BA-8E49-59FE
/// @file
/// The list of networks, given to the scan route.
#pragma once

#include <expected>

#include "api/wifi_scan.hpp"
#include "boot/wifi_roaming.hpp"
#include "setup_ap/scan_driver.hpp"

namespace setup_ap {

/// Scans and ranks; refuses while a firmware update is being received.
// uses-cert: stamp GOLD B304-B6E0-C9BD-8317
class WifiScanAdapter : public api::IWifiScan {
public:
    /// The driver and the state of the update must outlive the adapter.
    WifiScanAdapter(IScanDriver& driver,
                    const boot::IOtaState& update) noexcept;

    /// The ranked networks. The driver bounds its own duration, well
    /// inside the deadline of the route.
    [[nodiscard]] std::expected<api::WifiScanReport, api::PortFailure> scan(
        core::Delay<core::ms> deadline) override;

private:
    IScanDriver& driver_;
    const boot::IOtaState& update_;
};

}  // namespace setup_ap
