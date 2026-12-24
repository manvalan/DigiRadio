// uses-cert: stamp-file GOLD 6A4B-43F8-9906-5909
/// @file
/// The reset line of the chip with its boot mode line.

#include "radio/smode_reset_pin.hpp"

#include "radio/boot_constants.hpp"

namespace radio {

// uses-cert: stamp GOLD DD58-662E-70FD-F9CE
SmodeResetPin::SmodeResetPin(platform::IGpioPin& rstb,
                             platform::IGpioPin& smode) noexcept
    : rstb_(rstb), smode_(smode)
{
}

// uses-cert: stamp GOLD 4BAF-8282-8F8D-C7AE
platform::PlatformStatus SmodeResetPin::setOutput(core::PinLevel level)
{
    if (level != kRstbReleased) {
        return rstb_.setOutput(level);
    }
    return smode_.setOutput(kSmodeSpi).and_then(
        [&] { return rstb_.setOutput(level); });
}

// uses-cert: stamp GOLD F573-DCF4-BAE3-0336
platform::PlatformResult<core::PinLevel> SmodeResetPin::readLevel() const
{
    return rstb_.readLevel();
}

// uses-cert: stamp GOLD 9C68-A6A5-1505-F395
platform::PlatformStatus SmodeResetPin::releaseToHighZ()
{
    return rstb_.releaseToHighZ();
}

}  // namespace radio
