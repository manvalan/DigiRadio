// uses-cert: stamp-file GOLD 2F71-A8B5-8AFC-B238
/// @file
/// Port to the ADAU1452 start pins, over two board GPIO pins.
#pragma once

#include <expected>

#include "dsp/dsp_pins.hpp"
#include "platform/gpio_pin.hpp"

namespace dsp {

/// The reset line is active low and SELFBOOT is held low.
// uses-cert: stamp GOLD 8FD9-7EB3-DF47-971D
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

private:
    platform::IGpioPin& reset_;
    platform::IGpioPin& selfBoot_;
};

}  // namespace dsp
