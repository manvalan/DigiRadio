// uses-cert: stamp-file GOLD BA25-BE2A-638E-CF6D
/// @file
/// Drives one pin at a time for a limited time, then lets it float.
#pragma once

#include <cstdint>
#include <optional>

#include "core/gpio_number.hpp"
#include "core/quantity.hpp"
#include "platform/analog_gate.hpp"
#include "platform/gpio_pin.hpp"
#include "platform/pin_source.hpp"
#include "platform/platform_error.hpp"
#include "platform/probe_request.hpp"

namespace platform {

/// The pin probe. At most one pin is held; the caller passes the time in
/// and calls tick often enough to end the probe.
// uses-cert: stamp GOLD FDC9-4A17-08D6-BE4A
class PinProbe {
public:
    /// Probes the pins of the source and asks the gate before driving a
    /// pin of the analog domain. Both must outlive the probe.
    // uses-cert: stamp GOLD D908-7A72-BAD4-51F6
    PinProbe(IPinSource& pins, const AnalogGate& analog) noexcept
        : pins_(pins), analog_(analog)
    {
    }

    /// Drives the requested pin. Busy while a pin is held; BadArgument for
    /// a pin that may not be driven or that the source does not have;
    /// NotPowered for a pin of the analog domain while it is off or not
    /// settled. On any failure no pin is held.
    [[nodiscard]] PlatformStatus start(
        const ProbeRequest& request, std::uint32_t nowMs);

    /// Releases the held pin once its time has elapsed, or at once when it
    /// is a pin of the analog domain that the gate no longer allows. If the
    /// release fails the pin stays held, so the next tick tries again.
    [[nodiscard]] PlatformStatus tick(std::uint32_t nowMs);

    /// Whether a pin is held.
    // uses-cert: stamp GOLD 35E6-2600-2082-700B
    [[nodiscard]] bool busy() const noexcept { return held_.has_value(); }

private:
    /// The pin that is driven, since when and for how long.
    // uses-cert: stamp GOLD EC07-EF71-EE66-9AB6
    struct HeldPin {
        /// The driven pin.
        IGpioPin& pin;
        /// Its GPIO number.
        core::GpioNumber gpio;
        /// Clock reading of the start, in milliseconds.
        std::uint32_t startedMs;
        /// Time to hold the pin.
        core::Delay<core::ms> hold;
    };

    /// False for a pin of the analog domain that the gate does not yet
    /// allow: driving it would power an unpowered chip.
    [[nodiscard]] bool mayDrive(
        core::GpioNumber gpio, std::uint32_t nowMs) const noexcept;

    /// True while the held pin is within its window and may stay driven.
    [[nodiscard]] bool mayStayHeld(std::uint32_t nowMs) const noexcept;

    /// Floats a pin whose drive failed, which may have left the line
    /// driven. Best effort: the caller reports the drive error, which is
    /// the cause, so a failure of the release is not reported.
    static void floatPin(IGpioPin& pin);

    IPinSource& pins_;
    const AnalogGate& analog_;
    /// Present only while a pin is driven.
    std::optional<HeldPin> held_;
};

}  // namespace platform
