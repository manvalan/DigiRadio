// uses-cert: stamp-file GOLD 32BD-663A-248C-9273
/// @file
/// Gate, scan and ranking.

#include "setup_ap/wifi_scan_adapter.hpp"

#include <utility>

#include "setup_ap/rank_networks.hpp"

namespace setup_ap {

namespace {

/// The answer of the route for a failed scan.
// uses-cert: stamp GOLD D188-BFEF-78DC-98F0
api::PortFailure portFailureOf(ScanError cause)
{
    return cause == ScanError::Busy ? api::PortFailure::Busy
                                    : api::PortFailure::Unavailable;
}

}  // namespace

// uses-cert: stamp GOLD 5669-B6D4-0FB3-91B1
WifiScanAdapter::WifiScanAdapter(IScanDriver& driver,
                                 const boot::IOtaState& update) noexcept
    : driver_(driver), update_(update)
{
}

// uses-cert: stamp GOLD 0704-BEC8-DD18-4566
std::expected<api::WifiScanReport, api::PortFailure> WifiScanAdapter::scan(
    core::Delay<core::ms> /*deadline*/)
{
    if (update_.inProgress()) {
        return std::unexpected(api::PortFailure::Busy);
    }
    auto heard = driver_.scanAll();
    if (!heard) {
        return std::unexpected(portFailureOf(heard.error()));
    }
    return api::WifiScanReport{rankNetworks(std::move(*heard))};
}

}  // namespace setup_ap
