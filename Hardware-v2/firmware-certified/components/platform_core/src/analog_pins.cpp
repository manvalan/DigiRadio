// uses-cert: stamp-file GOLD 69AB-A1F1-F586-8577
/// @file
/// Release of the analog pins.
#include "platform/analog_pins.hpp"

#include <algorithm>
#include <cstdint>

namespace platform {

// uses-cert: stamp GOLD 9662-BB59-2A88-7B74
AnalogPins AnalogPins::fromSource(IPinSource& source) noexcept
{
    AnalogPins pins;
    std::ranges::transform(
        kAnalogDomainPins, pins.pins_.begin(),
        [&source](std::uint8_t gpio) { return source.pin(gpio); });
    return pins;
}

// uses-cert: stamp GOLD 2590-F045-DF4E-0858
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
