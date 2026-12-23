// uses-cert: stamp-file GOLD 029C-9396-867E-9F53
/// @file
/// Gate, scan and ranking.

#include "setup_ap/wifi_scan_adapter.hpp"

#include <algorithm>
#include <utility>

#include "setup_ap/rank_networks.hpp"
#include "setup_ap/scan_constants.hpp"

namespace setup_ap {

namespace {

/// The answer of the route for a failed scan.
// uses-cert: stamp GOLD 2699-0163-9C17-FB3F
api::PortFailure portFailureOf(ScanError cause)
{
    switch (cause) {
        case ScanError::Busy:
            return api::PortFailure::Busy;
        case ScanError::Timeout:
            return api::PortFailure::Timeout;
        case ScanError::Radio:
            break;
    }
    return api::PortFailure::Unavailable;
}

}  // namespace

// uses-cert: stamp GOLD 8AC7-51EE-A2D5-CCF9
WifiScanAdapter::WifiScanAdapter(IScanDriver& driver,
                                 const boot::IOtaState& update) noexcept
    : driver_(driver), update_(update)
{
}

// uses-cert: stamp GOLD 1FD8-1EDB-0A84-B7C8
std::expected<api::WifiScanReport, api::PortFailure> WifiScanAdapter::scan(
    core::Delay<core::ms> deadline)
{
    if (update_.inProgress()) {
        return std::unexpected(api::PortFailure::Busy);
    }
    auto heard = driver_.scanAll(std::min(deadline, kScanTimeLimit));
    if (!heard) {
        return std::unexpected(portFailureOf(heard.error()));
    }
    return api::WifiScanReport{rankNetworks(std::move(*heard))};
}

}  // namespace setup_ap
