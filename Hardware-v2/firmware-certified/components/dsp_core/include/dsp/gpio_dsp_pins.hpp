// uses-cert: stamp-file GOLD D799-C64A-2793-B550
/// @file
/// Port to the ADAU1452 start pins, over two board GPIO pins.
#pragma once

#include <expected>

#include "dsp/dsp_pins.hpp"
#include "platform/gpio_pin.hpp"

namespace dsp {

/// The reset line is active low; SELFBOOT is held low across the reset and
/// then floats.
// uses-cert: stamp GOLD 4F11-61C6-17C4-8D46
class GpioDspPins final : public IDspPins {
public:
    /// Both pins must outlive the object; no line is touched here.
    GpioDspPins(platform::IGpioPin& reset,
                platform::IGpioPin& selfBoot) noexcept;

    /// Drives the reset line low.
    std::expected<void, DspError> holdReset() override;

    /// Drives the reset line high.
    std::expected<void, DspError> releaseReset() override;

    /// Drives the SELFBOOT line low.
    std::expected<void, DspError> holdSelfBootLow() override;

    /// Floats the SELFBOOT line.
    std::expected<void, DspError> releaseSelfBoot() override;

    /// Floats both lines; the second is tried even if the first fails.
    std::expected<void, DspError> releaseAll() override;

private:
    platform::IGpioPin& reset_;
    platform::IGpioPin& selfBoot_;
};

}  // namespace dsp
