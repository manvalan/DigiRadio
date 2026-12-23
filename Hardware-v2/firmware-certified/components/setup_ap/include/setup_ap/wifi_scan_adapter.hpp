// uses-cert: stamp-file GOLD A40B-510E-2EEC-1E76
/// @file
/// The list of networks, given to the scan route.
#pragma once

#include <expected>

#include "api/wifi_scan.hpp"
#include "boot/wifi_roaming.hpp"
#include "setup_ap/scan_driver.hpp"

namespace setup_ap {

/// Scans and ranks; refuses while a firmware update is being received.
// uses-cert: stamp GOLD 96BD-77D4-8DD4-B18A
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
