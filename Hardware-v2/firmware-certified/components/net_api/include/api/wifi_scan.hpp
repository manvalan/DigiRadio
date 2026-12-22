// uses-cert: stamp-file GOLD 4D9D-985E-2F1D-5014
/// @file
/// Port to the search of the networks nearby.
#pragma once

#include <expected>

#include "api/port_failure.hpp"
#include "api/wifi_views.hpp"
#include "core/quantity.hpp"

namespace api {

/// Looks for the networks nearby; it changes no configuration.
// uses-cert: stamp GOLD 1E8B-7A29-173D-1DB1
class IWifiScan {
public:
    /// Lets the concrete port release its resources.
    virtual ~IWifiScan() = default;

    /// The networks, or Timeout past the deadline. It blocks.
    [[nodiscard]] virtual std::expected<WifiScanReport, PortFailure> scan(
        core::Delay<core::ms> deadline) = 0;
};

}  // namespace api
