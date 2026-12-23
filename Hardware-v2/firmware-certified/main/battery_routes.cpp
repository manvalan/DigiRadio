// uses-cert: stamp-file GOLD 0F85-EF7A-2792-561E
/// @file
/// Construction of the battery routes of the API.
#include "battery_routes.hpp"

namespace firmware {

// uses-cert: stamp GOLD 3E83-7B99-9DA0-E51D
BatteryRoute::BatteryRoute(const api::BatteryDeclarationPorts& ports,
                           const power::PowerStatusCell& status) noexcept
    : declaration(ports),
      endpoint(api::BatteryReadingPorts{ports.store, status, ports.gate})
{
}

}  // namespace firmware
