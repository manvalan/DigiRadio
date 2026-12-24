// uses-cert: stamp-file GOLD 99D8-8737-E514-EDD6
/// @file
/// The reset line of the chip, driven only while the analog side allows it.
#pragma once

#include "platform/gpio_pin.hpp"
#include "radio/analog_window.hpp"

namespace radio {

/// RSTB behind the analog window, read again at every write. With the
/// section off the line is never driven: asserting the reset does nothing,
/// as the line already floats, and releasing it is NotPowered. After a new
/// power-on only the assertion goes through, until the window is opened.
// uses-cert: stamp GOLD 52F0-6077-E6D6-73B0
class GatedResetPin final : public platform::IGpioPin {
public:
    /// Both must outlive the gate.
    GatedResetPin(platform::IGpioPin& pin,
                  const AnalogWindow& window) noexcept;

    /// Drives the line when the window allows that level.
    [[nodiscard]] platform::PlatformStatus setOutput(
        core::PinLevel level) override;

    /// Level on the line now; reading drives nothing.
    [[nodiscard]] platform::PlatformResult<core::PinLevel> readLevel()
        const override;

    /// Releasing the line is always safe.
    [[nodiscard]] platform::PlatformStatus releaseToHighZ() override;

private:
    platform::IGpioPin& pin_;
    const AnalogWindow& window_;
};

}  // namespace radio
