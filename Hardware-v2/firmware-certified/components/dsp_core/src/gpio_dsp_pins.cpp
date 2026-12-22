// uses-cert: stamp-file GOLD C40F-C864-997B-E185
/// @file
/// Levels of the ADAU1452 start pins.

#include "dsp/gpio_dsp_pins.hpp"

#include "dsp/platform_errors.hpp"

namespace dsp {

// uses-cert: stamp GOLD 35DD-F2E0-A3E8-97C0
GpioDspPins::GpioDspPins(platform::IGpioPin& reset,
                         platform::IGpioPin& selfBoot) noexcept
    : reset_(reset), selfBoot_(selfBoot)
{
}

// uses-cert: stamp GOLD C985-4D42-306E-0594
std::expected<void, DspError> GpioDspPins::holdReset()
{
    return toDspStatus(reset_.setOutput(core::PinLevel::Low));
}

// uses-cert: stamp GOLD DEC7-7708-B529-0EFD
std::expected<void, DspError> GpioDspPins::releaseReset()
{
    return toDspStatus(reset_.setOutput(core::PinLevel::High));
}

// uses-cert: stamp GOLD FBF3-59D2-2729-0666
std::expected<void, DspError> GpioDspPins::holdSelfBootLow()
{
    return toDspStatus(selfBoot_.setOutput(core::PinLevel::Low));
}

// uses-cert: stamp GOLD 13D9-4A1B-F195-3C0D
std::expected<void, DspError> GpioDspPins::releaseSelfBoot()
{
    return toDspStatus(selfBoot_.releaseToHighZ());
}

// uses-cert: stamp GOLD 4250-85BB-BC0B-561A
std::expected<void, DspError> GpioDspPins::releaseAll()
{
    const auto reset = toDspStatus(reset_.releaseToHighZ());
    const auto selfBoot = releaseSelfBoot();
    return reset.and_then([&selfBoot] { return selfBoot; });
}

}  // namespace dsp
