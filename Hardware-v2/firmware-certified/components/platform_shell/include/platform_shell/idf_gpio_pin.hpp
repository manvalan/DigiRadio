// uses-cert: stamp-file GOLD FB5D-30C3-BFB4-F965
/// @file
/// ESP-IDF implementation of one GPIO pin.
#pragma once

#include <cstdint>

#include "core/gpio_number.hpp"
#include "platform/gpio_pin.hpp"
#include "platform/platform_error.hpp"

namespace platform_shell {

/// One GPIO of the ESP32. Compiled for the target only.
// uses-cert: stamp GOLD EF6F-16BD-11B9-E062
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
        std::uint8_t level) override;

    /// Level on the line: 0 or 1. ESP-IDF reports no error for this read,
    /// and a pin whose input was never enabled reads 0.
    [[nodiscard]] platform::PlatformResult<std::uint8_t> readLevel()
        const override;

    /// Removes the pulls and makes the pin an input, so the line floats.
    [[nodiscard]] platform::PlatformStatus releaseToHighZ() override;

private:
    core::GpioNumber gpio_;
};

}  // namespace platform_shell
