// uses-cert: stamp-file GOLD A558-CACF-643F-B003
/// @file
/// Keeps the ESP32 pins wired to the analog domain floating while it is off.
#pragma once

#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <span>

#include "platform/board_constants.hpp"
#include "platform/gpio_pin.hpp"
#include "platform/platform_error.hpp"
#include "platform/power_rails.hpp"

namespace platform {

/// True when the list names the GPIO.
template <std::size_t Count>
// uses-cert: stamp GOLD 1D04-6DB6-4746-B8A4
[[nodiscard]] constexpr bool containsPin(
    const std::array<std::uint8_t, Count>& pins, std::uint8_t gpio) noexcept
{
    return std::ranges::find(pins, gpio) != pins.end();
}

// The gate is only as safe as the list it floats.
static_assert(kAnalogDomainPins.size() == kAnalogDomainPinCount);
static_assert(containsPin(kAnalogDomainPins, kPinBtUartRx));
static_assert(containsPin(kAnalogDomainPins, kPinBtUartTx));
static_assert(containsPin(kAnalogDomainPins, kPinBtSysCtrl));
static_assert(containsPin(kAnalogDomainPins, kPinBtReset));
static_assert(!containsPin(kAnalogDomainPins, kPinEnableAnalog));
static_assert(!containsPin(kAnalogDomainPins, kPinBootButton));

/// True when the GPIO is wired to the analog domain.
// uses-cert: stamp GOLD BD27-FF9D-B3C5-E540
[[nodiscard]] inline bool isAnalogDomainPin(std::uint8_t gpio) noexcept
{
    return containsPin(kAnalogDomainPins, gpio);
}

/// Orders the power switch and the analog pins so that the ESP32 never
/// powers the unpowered chips through its GPIOs.
// uses-cert: stamp GOLD 559C-773F-B346-DC2B
class AnalogGate {
public:
    /// One pin for each entry of kAnalogDomainPins.
    using AnalogPins =
        std::span<IGpioPin* const, kAnalogDomainPins.size()>;

    /// Takes the power switch and the analog pins: entry i must be the pin
    /// of GPIO kAnalogDomainPins[i], which only the caller can check. The
    /// list, the pins and the switch outlive the gate.
    // uses-cert: stamp GOLD DC69-6240-4A08-D5D1
    AnalogGate(PowerRails& rails, AnalogPins analogPins) noexcept
        : rails_{rails}, analogPins_{analogPins}
    {
    }

    /// Cuts the analog power, then floats every analog pin. Every step runs
    /// even after a failure. A failure to cut the power is returned first,
    /// then BadArgument for a null entry, then the first pin error.
    [[nodiscard]] PlatformStatus bootSafe();

    /// Floats every analog pin, then cuts the analog power. Every step runs
    /// even after a failure. BadArgument for a null entry is returned first,
    /// then the first pin error, then a failure to cut the power.
    [[nodiscard]] PlatformStatus shutDown();

    /// True when the analog domain is on and settled.
    [[nodiscard]] bool mayUseAnalogPins(std::uint32_t nowMs) const noexcept;

private:
    /// Floats every analog pin there is, going on past failures. Returns
    /// BadArgument when an entry is null, else the first error.
    [[nodiscard]] PlatformStatus releaseAnalogPins();

    PowerRails& rails_;
    AnalogPins analogPins_;
};

}  // namespace platform
