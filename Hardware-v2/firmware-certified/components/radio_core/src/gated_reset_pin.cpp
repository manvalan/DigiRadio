// uses-cert: stamp-file GOLD 569B-C39D-D7FA-688B
/// @file
/// The gated reset line.

#include "radio/gated_reset_pin.hpp"

#include "radio/boot_constants.hpp"

namespace radio {

// uses-cert: stamp GOLD 6DD1-BA0A-4665-E466
GatedResetPin::GatedResetPin(platform::IGpioPin& pin,
                             const AnalogWindow& window) noexcept
    : pin_(pin), window_(window)
{
}

// uses-cert: stamp GOLD 54BE-CE85-87DE-1026
platform::PlatformStatus GatedResetPin::setOutput(core::PinLevel level)
{
    const bool asserting = level == kRstbAsserted;
    if (asserting && !window_.isOn()) {
        return {};
    }
    if (!asserting && !window_.isUsable()) {
        return std::unexpected(platform::PlatformError::NotPowered);
    }
    return pin_.setOutput(level);
}

// uses-cert: stamp GOLD 75BD-8224-066F-227B
platform::PlatformResult<core::PinLevel> GatedResetPin::readLevel() const
{
    return pin_.readLevel();
}

// uses-cert: stamp GOLD 09FA-534A-4214-3AA3
platform::PlatformStatus GatedResetPin::releaseToHighZ()
{
    return pin_.releaseToHighZ();
}

}  // namespace radio
