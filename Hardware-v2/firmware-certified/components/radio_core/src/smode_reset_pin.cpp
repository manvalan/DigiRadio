// uses-cert: stamp-file GOLD 0B6A-0966-BDC1-8A5F
/// @file
/// The reset line of the chip with its boot mode line.

#include "radio/smode_reset_pin.hpp"

#include "radio/boot_constants.hpp"

namespace radio {

// uses-cert: stamp GOLD 0CF3-4850-B960-5863
SmodeResetPin::SmodeResetPin(platform::IGpioPin& rstb,
                             platform::IGpioPin& smode) noexcept
    : rstb_(rstb), smode_(smode)
{
}

// uses-cert: stamp GOLD 6E36-0BC0-5590-863B
platform::PlatformStatus SmodeResetPin::setOutput(core::PinLevel level)
{
    if (level != kRstbReleased) {
        return rstb_.setOutput(level);
    }
    return smode_.setOutput(kSmodeSpi).and_then(
        [&] { return rstb_.setOutput(level); });
}

// uses-cert: stamp GOLD 2B4B-A7DB-B828-CD06
platform::PlatformResult<core::PinLevel> SmodeResetPin::readLevel() const
{
    return rstb_.readLevel();
}

// uses-cert: stamp GOLD 70B1-F2E3-020B-1196
platform::PlatformStatus SmodeResetPin::releaseToHighZ()
{
    return rstb_.releaseToHighZ();
}

}  // namespace radio
