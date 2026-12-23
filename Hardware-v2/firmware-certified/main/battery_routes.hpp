// uses-cert: stamp-file GOLD BC05-7C55-54A7-904D
/// @file
/// Composition of the battery reading of the API.
#pragma once

#include "api/battery_reading_endpoint.hpp"

namespace firmware {

/// GET /api/system/battery over the stored declaration and the status the
/// power monitor publishes.
// uses-cert: stamp GOLD DCF8-07C1-EF02-BC64
struct BatteryRoute {
    /// Builds the route; all three outlive it.
    BatteryRoute(const power::IBatteryFitment& fitment,
                 const power::PowerStatusCell& status,
                 const api::ICommandGate& gate) noexcept;

    /// The route.
    api::BatteryReadingEndpoint endpoint;
};

}  // namespace firmware
