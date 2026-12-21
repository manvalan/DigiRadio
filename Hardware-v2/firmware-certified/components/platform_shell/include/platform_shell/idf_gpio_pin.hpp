/// @file
/// ESP-IDF implementation of one GPIO pin.
#pragma once

#include <cstdint>

#include "platform/gpio_pin.hpp"
#include "platform/platform_error.hpp"

namespace platform_shell {

/// One GPIO of the ESP32. Compiled for the target only.
class IdfGpioPin final : public platform::IGpioPin {
public:
    /// Names the GPIO without touching the hardware.
    explicit IdfGpioPin(std::uint8_t gpio) noexcept : gpio_{gpio} {}

    /// Sets the level, then enables the output, so the line never shows a
    /// level left by an earlier use. The input stays enabled, so that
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
    std::uint8_t gpio_;
};

}  // namespace platform_shell
