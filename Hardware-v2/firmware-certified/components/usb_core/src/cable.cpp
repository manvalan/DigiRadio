// uses-cert: stamp-file GOLD AA33-F455-1F3F-CA96
/// @file
/// VBUS_GD read by the power task, as a cable.
#include "usb/cable.hpp"

namespace usb {

// uses-cert: stamp GOLD 235A-4563-96E2-FBCF
CableState cableOf(const power::PowerStatus& status) noexcept
{
    if (!status.reading.has_value() || !status.reading->vbus.has_value()) {
        return CableState::Unknown;
    }
    return *status.reading->vbus == power::VbusPresence::Present
               ? CableState::Present
               : CableState::Absent;
}

}  // namespace usb
