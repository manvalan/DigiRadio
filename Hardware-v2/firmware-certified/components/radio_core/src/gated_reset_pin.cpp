// uses-cert: stamp-file GOLD 3309-16EE-E547-EE9D
/// @file
/// The gated reset line.

#include "radio/gated_reset_pin.hpp"

#include "radio/boot_constants.hpp"

namespace radio {

// uses-cert: stamp GOLD DE91-BAEF-6D69-7E1E
GatedResetPin::GatedResetPin(platform::IGpioPin& pin,
                             const AnalogWindow& window) noexcept
    : pin_(pin), window_(window)
{
}

// uses-cert: stamp GOLD 033E-1699-9DDC-D69E
platform::PlatformStatus GatedResetPin::setOutput(std::uint8_t level)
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

// uses-cert: stamp GOLD 2205-0242-45FE-9AC0
platform::PlatformResult<std::uint8_t> GatedResetPin::readLevel() const
{
    return pin_.readLevel();
}

// uses-cert: stamp GOLD 96EE-2D9D-4E2B-5D9E
platform::PlatformStatus GatedResetPin::releaseToHighZ()
{
    return pin_.releaseToHighZ();
}

}  // namespace radio
