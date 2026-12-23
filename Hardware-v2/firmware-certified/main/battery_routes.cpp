// uses-cert: stamp-file GOLD 8438-6C75-B2B0-C0DF
/// @file
/// Construction of the battery reading of the API.
#include "battery_routes.hpp"

namespace firmware {

// uses-cert: stamp GOLD D5B6-D664-EC4E-7337
BatteryRoute::BatteryRoute(const power::IBatteryFitment& fitment,
                           const power::PowerStatusCell& status,
                           const api::ICommandGate& gate) noexcept
    : endpoint(api::BatteryReadingPorts{fitment, status, gate})
{
}

}  // namespace firmware
