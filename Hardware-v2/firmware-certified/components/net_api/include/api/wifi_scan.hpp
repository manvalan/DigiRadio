// uses-cert: stamp-file GOLD 011C-D8B7-479E-3183
/// @file
/// Port to the search of the networks nearby.
#pragma once

#include <expected>

#include "api/port_failure.hpp"
#include "api/wifi_views.hpp"
#include "core/quantity.hpp"

namespace api {

/// Looks for the networks nearby; it changes no configuration.
// uses-cert: stamp GOLD C99A-464C-355D-04F5
class IWifiScan {
public:
    /// Lets the concrete port release its resources.
    virtual ~IWifiScan() = default;

    /// The networks, or Timeout past the deadline. It blocks.
    [[nodiscard]] virtual std::expected<WifiScanReport, PortFailure> scan(
        core::Delay<core::ms> deadline) = 0;
};

}  // namespace api
