// uses-cert: stamp-file GOLD 44BC-965D-2A63-67AF
/// @file
/// USB or battery, from the charger reading.
#include "composition/supply_of.hpp"

namespace composition {

// uses-cert: stamp GOLD 4F39-7AA4-A608-8FCD
power::SupplyKind supplyOf(const power::PowerStatus& status) noexcept
{
    if (!status.reading) {
        return power::SupplyKind::Usb;
    }
    const power::InputSource source = status.reading->status.source;
    const bool unfed = source == power::InputSource::None ||
        source == power::InputSource::Otg;
    return unfed ? power::SupplyKind::Battery : power::SupplyKind::Usb;
}

}  // namespace composition
