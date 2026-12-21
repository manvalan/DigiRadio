// uses-cert: stamp-file GOLD BC25-DADC-815E-72A1
/// @file
/// Levels of the ADAU1452 start pins.

#include "dsp/gpio_dsp_pins.hpp"

#include "dsp/platform_errors.hpp"

namespace dsp {

// uses-cert: stamp GOLD D6A2-9378-17C2-E536
GpioDspPins::GpioDspPins(platform::IGpioPin& reset,
                         platform::IGpioPin& selfBoot) noexcept
    : reset_(reset), selfBoot_(selfBoot)
{
}

// uses-cert: stamp GOLD A698-C9F0-FA72-781E
std::expected<void, DspError> GpioDspPins::holdReset()
{
    return toDspStatus(reset_.setOutput(0));
}

// uses-cert: stamp GOLD 9811-C6C7-F7DE-2311
std::expected<void, DspError> GpioDspPins::releaseReset()
{
    return toDspStatus(reset_.setOutput(1));
}

// uses-cert: stamp GOLD 223D-62B8-E5E0-FBBC
std::expected<void, DspError> GpioDspPins::holdSelfBootLow()
{
    return toDspStatus(selfBoot_.setOutput(0));
}

}  // namespace dsp
