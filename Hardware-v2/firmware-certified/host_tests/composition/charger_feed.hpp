// uses-cert: stamp-file GOLD 9326-CE53-7BD7-761A
/// @file
/// A charger reading whose signals all agree on where the board is fed
/// from, for the tests of what composition does on battery.
#pragma once

#include "power/power_status.hpp"

namespace composition_test {

/// The reading of a charger fed from that source: on no input (or OTG)
/// PG_STAT is not good and VBUS_GD is clear, on any other both say fed.
// uses-cert: stamp GOLD 4DD6-3EA8-1DE9-5707
inline power::PowerStatus fedFrom(power::InputSource source)
{
    const bool battery = source == power::InputSource::None ||
        source == power::InputSource::Otg;
    power::PowerStatus status{};
    status.reading = power::ChargerReading{.status = {}};
    status.reading->status.source = source;
    status.reading->status.input =
        battery ? power::InputPower::NotGood : power::InputPower::Good;
    status.reading->vbus =
        battery ? power::VbusPresence::Absent : power::VbusPresence::Present;
    return status;
}

}  // namespace composition_test
