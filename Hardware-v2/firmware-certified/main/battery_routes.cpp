// uses-cert: stamp-file GOLD D82F-352B-805D-84CC
/// @file
/// Construction of the battery routes of the API.
#include "battery_routes.hpp"

namespace firmware {

// uses-cert: stamp GOLD FE5D-FF7C-C8B6-2336
BatteryRoute::BatteryRoute(const api::BatteryDeclarationPorts& ports,
                           const power::PowerStatusCell& status) noexcept
    : declaration(ports),
      endpoint(api::BatteryReadingPorts{ports.store, status, ports.gate})
{
}

}  // namespace firmware
