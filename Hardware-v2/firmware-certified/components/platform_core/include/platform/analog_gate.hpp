// uses-cert: stamp-file GOLD 67B2-B43F-1EDC-4CE6
/// @file
/// Keeps the ESP32 pins wired to the analog domain floating while it is off.
#pragma once

#include <algorithm>
#include <cstdint>
#include <span>

#include "platform/board_constants.hpp"
#include "platform/gpio_pin.hpp"
#include "platform/platform_error.hpp"
#include "platform/power_rails.hpp"

namespace platform {

/// True when the GPIO is wired to the analog domain.
// uses-cert: stamp GOLD 2711-119C-81D5-D235
[[nodiscard]] inline bool isAnalogDomainPin(std::uint8_t gpio) noexcept
{
    return std::ranges::find(kAnalogDomainPins, gpio)
        != kAnalogDomainPins.end();
}

/// Orders the power switch and the analog pins so that the ESP32 never
/// powers the unpowered chips through its GPIOs.
// uses-cert: stamp GOLD 72C6-9A69-27AB-1C34
class AnalogGate {
public:
    /// Takes the power switch and the pins of kAnalogDomainPins. The pins
    /// are not null and, like the switch, outlive the gate.
    // uses-cert: stamp GOLD 61B6-C68B-A6A5-E15F
    AnalogGate(
        PowerRails& rails, std::span<IGpioPin* const> analogPins) noexcept
        : rails_{rails}, analogPins_{analogPins}
    {
    }

    /// Cuts the analog power, then floats every analog pin. Every step runs
    /// even after a failure; the first error is returned.
    [[nodiscard]] PlatformStatus bootSafe();

    /// Floats every analog pin, then cuts the analog power. Every step runs
    /// even after a failure; the first error is returned.
    [[nodiscard]] PlatformStatus shutDown();

    /// True when the analog domain is on and settled.
    [[nodiscard]] bool mayUseAnalogPins(std::uint32_t nowMs) const noexcept;

private:
    /// Floats every analog pin, going on past failures. Returns the first
    /// error.
    [[nodiscard]] PlatformStatus releaseAnalogPins();

    PowerRails& rails_;
    std::span<IGpioPin* const> analogPins_;
};

}  // namespace platform
