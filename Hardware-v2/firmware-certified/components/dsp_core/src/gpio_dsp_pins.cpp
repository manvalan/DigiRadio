// uses-cert: stamp-file GOLD B994-F591-98A9-2FA6
/// @file
/// Levels of the ADAU1452 start pins.

#include "dsp/gpio_dsp_pins.hpp"

#include "dsp/platform_errors.hpp"

namespace dsp {

// uses-cert: stamp GOLD 0ED5-F606-8357-0192
GpioDspPins::GpioDspPins(platform::IGpioPin& reset,
                         platform::IGpioPin& selfBoot) noexcept
    : reset_(reset), selfBoot_(selfBoot)
{
}

// uses-cert: stamp GOLD B782-22EF-D57F-26DA
std::expected<void, DspError> GpioDspPins::holdReset()
{
    return toDspStatus(reset_.setOutput(core::PinLevel::Low));
}

// uses-cert: stamp GOLD DB85-65A6-2DE4-9873
std::expected<void, DspError> GpioDspPins::releaseReset()
{
    return toDspStatus(reset_.setOutput(core::PinLevel::High));
}

// uses-cert: stamp GOLD 6360-A4F4-4F86-C691
std::expected<void, DspError> GpioDspPins::holdSelfBootLow()
{
    return toDspStatus(selfBoot_.setOutput(core::PinLevel::Low));
}

// uses-cert: stamp GOLD 5AAA-7BA1-5350-A282
std::expected<void, DspError> GpioDspPins::releaseSelfBoot()
{
    return toDspStatus(selfBoot_.releaseToHighZ());
}

// uses-cert: stamp GOLD 67DE-AA06-1E4B-1EFF
std::expected<void, DspError> GpioDspPins::releaseAll()
{
    const auto reset = toDspStatus(reset_.releaseToHighZ());
    const auto selfBoot = releaseSelfBoot();
    return reset.and_then([&selfBoot] { return selfBoot; });
}

}  // namespace dsp
