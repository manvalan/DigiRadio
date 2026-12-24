// uses-cert: stamp-file GOLD 638F-CFC6-D1D0-1906
/// @file
/// Composition of the battery routes of the API.
#pragma once

#include "api/battery_declaration.hpp"
#include "api/battery_reading_endpoint.hpp"

namespace firmware {

/// The declaration routes, which reach the store only through the charger's
/// identity, and GET /api/system/battery over the same store and the status
/// the power monitor publishes.
// uses-cert: stamp GOLD ACC2-89D0-1F41-4976
struct BatteryRoute {
    /// Builds the three routes; everything outlives them.
    BatteryRoute(const api::BatteryDeclarationPorts& ports,
                 const power::PowerStatusCell& status) noexcept;

    /// POST /api/battery/fitted/yes and no.
    api::BatteryDeclaration declaration;
    /// GET /api/system/battery.
    api::BatteryReadingEndpoint endpoint;
};

}  // namespace firmware
