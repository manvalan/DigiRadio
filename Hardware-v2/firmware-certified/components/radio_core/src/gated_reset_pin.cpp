// uses-cert: stamp-file GOLD FEFE-BE2E-E1F6-B323
/// @file
/// The gated reset line.

#include "radio/gated_reset_pin.hpp"

#include "radio/boot_constants.hpp"

namespace radio {

// uses-cert: stamp GOLD F2EF-9DAD-8334-EE92
GatedResetPin::GatedResetPin(platform::IGpioPin& pin,
                             const AnalogWindow& window) noexcept
    : pin_(pin), window_(window)
{
}

// uses-cert: stamp GOLD 6A12-09D7-77F5-A20E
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

// uses-cert: stamp GOLD 7822-40F8-73DF-5177
platform::PlatformResult<core::PinLevel> GatedResetPin::readLevel() const
{
    return pin_.readLevel();
}

// uses-cert: stamp GOLD 5580-4FDD-2D8F-A605
platform::PlatformStatus GatedResetPin::releaseToHighZ()
{
    return pin_.releaseToHighZ();
}

}  // namespace radio
