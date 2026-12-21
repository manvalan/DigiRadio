// uses-cert: stamp-file GOLD E559-F17B-B483-E90C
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

// uses-cert: stamp GOLD 4343-01BA-791B-7CEA
std::expected<void, DspError> GpioDspPins::holdReset()
{
    return toDspStatus(reset_.setOutput(0));
}

// uses-cert: stamp GOLD B3E2-03D9-10BE-8F44
std::expected<void, DspError> GpioDspPins::releaseReset()
{
    return toDspStatus(reset_.setOutput(1));
}

// uses-cert: stamp GOLD EB41-1D20-0B20-FB11
std::expected<void, DspError> GpioDspPins::holdSelfBootLow()
{
    return toDspStatus(selfBoot_.setOutput(0));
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
