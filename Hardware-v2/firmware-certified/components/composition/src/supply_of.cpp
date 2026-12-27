// uses-cert: stamp-file GOLD BA94-BB82-1ABB-0E07
/// @file
/// USB or battery, from the charger reading.
#include "composition/supply_of.hpp"

namespace composition {

namespace {

/// Whether any signal of the charger says that something feeds the board:
/// VBUS_STAT naming an input, PG_STAT good or VBUS_GD set. A VBUS_GD not
/// read is a doubt, and a doubt counts as fed.
// uses-cert: stamp GOLD 8338-D7BC-0C96-7B49
bool fed(const power::ChargerReading& reading) noexcept
{
    const power::InputSource source = reading.status.source;
    const bool named = source != power::InputSource::None &&
        source != power::InputSource::Otg;
    return named || reading.status.input == power::InputPower::Good ||
        reading.vbus != power::VbusPresence::Absent;
}

}  // namespace

// uses-cert: stamp GOLD 6B69-EF81-EAB6-502B
power::SupplyKind supplyOf(const power::PowerStatus& status) noexcept
{
    if (!status.reading || fed(*status.reading)) {
        return power::SupplyKind::Usb;
    }
    return power::SupplyKind::Battery;
}

}  // namespace composition
