// uses-cert: stamp-file GOLD 88CE-3401-3EAA-297E
/// @file
/// The external supply from the reading of the charger.

#include "power/external_power.hpp"

#include "power/power_constants.hpp"

namespace power {

// uses-cert: stamp GOLD 5467-1321-ABC8-DA19
ExternalPower externalPowerOf(
    const PowerStatus& status, core::Instant<core::ms> now) noexcept
{
    if (!status.reading ||
        now - status.reading->takenAt > kExternalPowerFresh) {
        return ExternalPower::Unknown;
    }
    const InputSource source = status.reading->status.source;
    if (source == InputSource::None || source == InputSource::Otg) {
        return ExternalPower::Absent;
    }
    return ExternalPower::Present;
}

}  // namespace power
