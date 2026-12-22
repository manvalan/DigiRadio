// uses-cert: stamp-file GOLD 5DEB-F673-CA05-CEA5
/// @file
/// The reset line of the chip with its boot mode line.

#include "radio/smode_reset_pin.hpp"

#include "radio/boot_constants.hpp"

namespace radio {

// uses-cert: stamp GOLD 7AAD-C2FB-05BC-F976
SmodeResetPin::SmodeResetPin(platform::IGpioPin& rstb,
                             platform::IGpioPin& smode) noexcept
    : rstb_(rstb), smode_(smode)
{
}

// uses-cert: stamp GOLD 8F53-9F1E-305C-29A4
platform::PlatformStatus SmodeResetPin::setOutput(std::uint8_t level)
{
    if (level != kRstbReleased) {
        return rstb_.setOutput(level);
    }
    return smode_.setOutput(kSmodeSpi).and_then(
        [&] { return rstb_.setOutput(level); });
}

// uses-cert: stamp GOLD 4A89-C437-D589-07ED
platform::PlatformResult<std::uint8_t> SmodeResetPin::readLevel() const
{
    return rstb_.readLevel();
}

// uses-cert: stamp GOLD 4837-CCED-A32A-8FF9
platform::PlatformStatus SmodeResetPin::releaseToHighZ()
{
    return rstb_.releaseToHighZ();
}

}  // namespace radio
