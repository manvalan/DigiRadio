// uses-cert: stamp-file GOLD E3F1-9093-88F1-0616
/// @file
/// Ordering of the analog power switch and the pins wired to the domain.
#include "platform/analog_gate.hpp"

namespace platform {

// uses-cert: stamp GOLD 75EB-BF5C-C329-6445
PlatformStatus AnalogGate::bootSafe()
{
    const PlatformStatus off = rails_.forceOff();
    const PlatformStatus released = releaseAnalogPins();
    return off.has_value() ? released : off;
}

// uses-cert: stamp GOLD F985-519D-F2D0-EB40
PlatformStatus AnalogGate::shutDown()
{
    const PlatformStatus released = releaseAnalogPins();
    const PlatformStatus off = rails_.disableAnalog();
    return released.has_value() ? off : released;
}

// uses-cert: stamp GOLD 216A-FD4C-78E1-72B3
PlatformStatus AnalogGate::releaseAnalogPins()
{
    PlatformStatus first{};
    bool missing = false;
    for (IGpioPin* const pin : analogPins_) {
        if (pin == nullptr) {
            missing = true;
            continue;
        }
        const PlatformStatus released = pin->releaseToHighZ();
        if (first.has_value()) {
            first = released;
        }
    }
    if (missing) {
        return std::unexpected(PlatformError::BadArgument);
    }
    return first;
}

// uses-cert: stamp GOLD 94EA-09F4-764F-5D31
bool AnalogGate::mayUseAnalogPins(std::uint32_t nowMs) const noexcept
{
    return rails_.settled(nowMs);
}

}  // namespace platform
