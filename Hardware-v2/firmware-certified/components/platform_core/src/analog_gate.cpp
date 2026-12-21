// uses-cert: stamp-file GOLD 2DF1-D842-19C9-8069
/// @file
/// Ordering of the analog power switch and the pins wired to the domain.
#include "platform/analog_gate.hpp"

namespace platform {

// uses-cert: stamp GOLD 3D01-3E8E-A71F-CA27
PlatformStatus AnalogGate::bootSafe()
{
    const PlatformStatus off = rails_.forceOff();
    const PlatformStatus released = releaseAnalogPins();
    return off.has_value() ? released : off;
}

// uses-cert: stamp GOLD 5F58-D1BB-FFEB-0AD5
PlatformStatus AnalogGate::shutDown()
{
    const PlatformStatus released = releaseAnalogPins();
    const PlatformStatus off = rails_.disableAnalog();
    return released.has_value() ? off : released;
}

// uses-cert: stamp GOLD D774-15A9-4CB4-8DDC
PlatformStatus AnalogGate::releaseAnalogPins()
{
    PlatformStatus first{};
    for (IGpioPin* const pin : analogPins_) {
        const PlatformStatus released = pin->releaseToHighZ();
        if (first.has_value()) {
            first = released;
        }
    }
    return first;
}

// uses-cert: stamp GOLD ECC8-492A-AEA0-1E41
bool AnalogGate::mayUseAnalogPins(std::uint32_t nowMs) const noexcept
{
    return rails_.settled(nowMs);
}

}  // namespace platform
