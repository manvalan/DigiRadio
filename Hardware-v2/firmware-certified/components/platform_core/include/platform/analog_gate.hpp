// uses-cert: stamp-file GOLD 8972-C120-6757-4C7D
/// @file
/// Keeps the ESP32 pins wired to the analog domain floating while it is off.
#pragma once

#include <algorithm>
#include <array>
#include <atomic>
#include <cstddef>
#include <cstdint>
#include <span>

#include "platform/board_constants.hpp"
#include "platform/explicit_command.hpp"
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
///
/// One task at a time may command the gate; any task may call its const
/// queries meanwhile. The grant of mayUseAnalogPins is withdrawn before the
/// first pin floats, but a task already between asking and driving a pin is
/// not waited for.
// uses-cert: stamp GOLD 0EBB-B4A9-2BB5-CA85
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

    /// Cuts the analog power, then floats every analog pin, whose use is
    /// refused from before the first one until a power-on. Every step runs
    /// even after a failure. A failure to cut the power is returned first,
    /// then BadArgument for a null entry, then the first pin error.
    [[nodiscard]] PlatformStatus bootSafe();

    /// Refuses the use of the analog pins, floats every one, then cuts the
    /// analog power; the refusal lasts until a power-on. Every step runs
    /// even after a failure. BadArgument for a null entry is returned first,
    /// then the first pin error, then a failure to cut the power.
    [[nodiscard]] PlatformStatus shutDown();

    /// The only way to power the analog domain: on a person's command, and
    /// remembering when. While it is already on, does nothing and keeps the
    /// first time. While locked for an OTA it fails with OtaInProgress and
    /// leaves the pin alone. On a pin error the domain stays off.
    [[nodiscard]] PlatformStatus enableAnalog(
        const ExplicitCommand& command, std::uint32_t nowMs);

    /// Refuses every power-on until unlockAfterOta. Call it before shutting
    /// the domain down for an OTA.
    void lockForOta() noexcept;

    /// Accepts power-on commands again; switches nothing.
    void unlockAfterOta() noexcept;

    /// True while the domain is off and an OTA is the reason: the gate is
    /// locked, or an OTA found the domain on and no command has powered it
    /// since.
    [[nodiscard]] bool analogOffByOta() const noexcept;

    /// True while the analog domain is powered, settled or not.
    [[nodiscard]] bool analogEnabled() const noexcept;

    /// True when the analog domain is on and settled, and the pins were not
    /// floated since the latest power-on command.
    [[nodiscard]] bool mayUseAnalogPins(std::uint32_t nowMs) const noexcept;

    /// Times the domain went from off to on since boot. A driver that sees
    /// it change knows its chip lost power and must start again. It may
    /// wrap; only a change matters.
    [[nodiscard]] std::uint32_t powerCycles() const noexcept;

private:
    /// Refuses the use of the pins, then floats every analog pin there is,
    /// going on past failures. Returns BadArgument when an entry is null,
    /// else the first error.
    [[nodiscard]] PlatformStatus releaseAnalogPins();

    /// Bookkeeping of a power-on that succeeded: newCycles is 1 when the
    /// domain was off before, 0 when it was already on.
    void notePoweredOn(std::uint32_t newCycles) noexcept;

    PowerRails& rails_;
    AnalogPins analogPins_;
    /// True while an OTA forbids power-on.
    std::atomic<bool> otaLocked_{false};
    /// True when an OTA found the domain on, until it is powered again.
    std::atomic<bool> cutByOta_{false};
    /// Off-to-on transitions since boot.
    std::atomic<std::uint32_t> powerCycles_{0};
    /// True from the floating of the pins until the next power-on command.
    std::atomic<bool> pinsWithdrawn_{false};
};

}  // namespace platform
