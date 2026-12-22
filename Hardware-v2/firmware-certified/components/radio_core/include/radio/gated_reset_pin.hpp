// uses-cert: stamp-file GOLD 5751-6E43-CC5A-D5F6
/// @file
/// The reset line of the chip, driven only while the analog side allows it.
#pragma once

#include <cstdint>

#include "platform/gpio_pin.hpp"
#include "radio/analog_window.hpp"

namespace radio {

/// RSTB behind the analog window, read again at every write. With the
/// section off the line is never driven: asserting the reset does nothing,
/// as the line already floats, and releasing it is NotPowered. After a new
/// power-on only the assertion goes through, until the window is opened.
// uses-cert: stamp GOLD 5959-22B3-442B-78AF
class GatedResetPin final : public platform::IGpioPin {
public:
    /// Both must outlive the gate.
    GatedResetPin(platform::IGpioPin& pin,
                  const AnalogWindow& window) noexcept;

    /// Drives the line when the window allows that level.
    [[nodiscard]] platform::PlatformStatus setOutput(
        std::uint8_t level) override;

    /// Level on the line now; reading drives nothing.
    [[nodiscard]] platform::PlatformResult<std::uint8_t> readLevel()
        const override;

    /// Releasing the line is always safe.
    [[nodiscard]] platform::PlatformStatus releaseToHighZ() override;

private:
    platform::IGpioPin& pin_;
    const AnalogWindow& window_;
};

}  // namespace radio
