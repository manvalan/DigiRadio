// uses-cert: stamp-file GOLD 2974-29C5-5E40-41A3
/// @file
/// ESP-IDF implementation of one GPIO pin.
#pragma once

#include <cstdint>

#include "core/gpio_number.hpp"
#include "core/pin_level.hpp"
#include "platform/gpio_pin.hpp"
#include "platform/platform_error.hpp"

namespace platform_shell {

/// One GPIO of the ESP32. Compiled for the target only.
// uses-cert: stamp GOLD 7232-C8E9-B01B-DA54
class IdfGpioPin final : public platform::IGpioPin {
public:
    /// Names the GPIO without touching the hardware.
    // uses-cert: stamp GOLD 8658-C91E-A0AA-9367
    explicit IdfGpioPin(core::GpioNumber gpio) noexcept : gpio_{gpio}
    {
    }

    /// Drops any pull, sets the level, then enables the output, so the
    /// line never shows a pull or a level left by an earlier use. The
    /// input stays enabled, so that
    /// readLevel reads the driven line.
    [[nodiscard]] platform::PlatformStatus setOutput(
        core::PinLevel level) override;

    /// Level on the line. ESP-IDF reports no error for this read,
    /// and a pin whose input was never enabled reads 0.
    [[nodiscard]] platform::PlatformResult<core::PinLevel> readLevel()
        const override;

    /// Removes the pulls and makes the pin an input, so the line floats.
    [[nodiscard]] platform::PlatformStatus releaseToHighZ() override;

private:
    core::GpioNumber gpio_;
};

}  // namespace platform_shell
