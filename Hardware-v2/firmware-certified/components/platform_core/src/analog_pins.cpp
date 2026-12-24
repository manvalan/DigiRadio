// uses-cert: stamp-file GOLD 26A4-4570-97F7-13FE
/// @file
/// Release of the analog pins.
#include "platform/analog_pins.hpp"

#include <algorithm>

namespace platform {

// uses-cert: stamp GOLD 9E8E-7343-370E-CB43
AnalogPins AnalogPins::fromSource(IPinSource& source) noexcept
{
    AnalogPins pins;
    std::ranges::transform(
        kAnalogDomainPins, pins.pins_.begin(),
        [&source](core::GpioNumber gpio) { return source.pin(gpio); });
    return pins;
}

// uses-cert: stamp GOLD 7119-9BE8-2360-1143
PlatformStatus AnalogPins::release()
{
    PlatformStatus first{};
    bool missing = false;
    for (IGpioPin* const pin : pins_) {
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

}  // namespace platform
