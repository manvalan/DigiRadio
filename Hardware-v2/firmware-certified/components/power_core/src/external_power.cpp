// uses-cert: stamp-file GOLD EB77-4183-AD4E-07C6
/// @file
/// The external supply from the reading of the charger.

#include "power/external_power.hpp"

#include "power/power_constants.hpp"

namespace power {

// uses-cert: stamp GOLD FCF9-71BD-98A0-5105
ExternalPower externalPowerOf(
    const PowerStatus& status, core::Instant<core::ms> now) noexcept
{
    if (!status.reading ||
        now - status.reading->takenAt > kExternalPowerFresh) {
        return ExternalPower::Unknown;
    }
    const ChargerStatus& charger = status.reading->status;
    // An input the charger does not call good does not feed the board: the
    // battery does, so it counts as absent.
    if (charger.source == InputSource::None ||
        charger.source == InputSource::Otg ||
        charger.input != InputPower::Good) {
        return ExternalPower::Absent;
    }
    return ExternalPower::Present;
}

}  // namespace power
