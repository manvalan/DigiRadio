// uses-cert: stamp-file GOLD 2810-3D13-83AD-C141
/// @file
/// Ports of the access point and of the station that shares its radio.
#pragma once

#include <expected>

#include "setup_ap/ap_config.hpp"
#include "setup_ap/ap_state.hpp"

namespace setup_ap {

/// The access point of the radio.
// uses-cert: stamp GOLD A3DE-05BD-F4B8-4175
class IAccessPoint {
public:
    /// Lets the concrete access point release its resources.
    virtual ~IAccessPoint() = default;

    /// Opens it with the configuration.
    [[nodiscard]] virtual std::expected<void, ApError> start(
        const ApConfig& config) = 0;

    /// Closes it, leaving the station as it is.
    [[nodiscard]] virtual std::expected<void, ApError> stop() = 0;
};

}  // namespace setup_ap
