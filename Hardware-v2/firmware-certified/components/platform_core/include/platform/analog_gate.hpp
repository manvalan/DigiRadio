// uses-cert: stamp-file GOLD AC81-1757-2EC2-5FE0
/// @file
/// Keeps the ESP32 pins wired to the analog domain floating while it is off.
#pragma once

#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <mutex>
#include <span>

#include "platform/board_constants.hpp"
#include "platform/explicit_command.hpp"
#include "platform/gate_record.hpp"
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
/// Any task may command the gate: the commands run one at a time, so an OTA
/// lock or a shutdown never falls inside a power-on. Any task may call the
/// const queries meanwhile; they do not wait. The grant of mayUseAnalogPins
/// is withdrawn before the first pin floats, but a task already between
/// asking and driving a pin is not waited for.
// uses-cert: stamp GOLD C869-82D2-7D08-A865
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

    /// The only way to power the analog domain: with a command token, and
    /// remembering when. From off, every analog pin is floated first: if one
    /// cannot be, the line is never driven high and that error is returned
    /// (BadArgument for a null entry). While it is already on, touches no pin
    /// and keeps the first time. While locked for an OTA it fails with
    /// OtaInProgress and leaves the pin alone. On a pin error the domain stays
    /// off.
    /// A success says whether this call powered the domain on.
    [[nodiscard]] PlatformResult<PowerChange> enableAnalog(
        const ExplicitCommand& command, std::uint32_t nowMs);

    /// Refuses every power-on until unlockAfterOta. Call it before shutting
    /// the domain down for an OTA.
    void lockForOta() noexcept;

    /// Accepts power-on commands again; switches nothing.
    void unlockAfterOta() noexcept;

    /// True from lockForOta until unlockAfterOta.
    [[nodiscard]] bool otaLocked() const noexcept;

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
    /// Floats every analog pin before a power-on from off, then asks the
    /// switch. An already powered domain keeps its pins.
    [[nodiscard]] PlatformResult<PowerChange> raise(
        const ExplicitCommand& command, std::uint32_t nowMs);

    PowerRails& rails_;
    AnalogPins analogPins_;
    GateRecord record_;
    /// Held by every command, so that only one writes the pins at a time.
    std::mutex writer_;
};

}  // namespace platform
