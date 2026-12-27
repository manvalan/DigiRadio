// uses-cert: stamp-file GOLD 45AD-28F0-80E1-5B0A
/// @file
/// The battery shutdown over the power side and the running image.
#include "ship_side.hpp"

#include "ship_constants.hpp"
#include "system_routes.hpp"

namespace firmware {

// uses-cert: stamp GOLD 255C-90F9-D2E7-8F82
ShipSide::ShipSide(const ShipSideParts& parts) noexcept
    : stored(parts.nvs),
      trace(stored),
      charger(parts.charger),
      trial(parts.system.confirmation.gate.image),
      entry({charger, trace},
            {parts.power.battery(), parts.system.update, trial}),
      job({entry, parts.power.control(), modem, kShipMode})
{
}

}  // namespace firmware
