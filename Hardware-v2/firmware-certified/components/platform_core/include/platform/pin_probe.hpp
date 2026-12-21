// uses-cert: stamp-file GOLD 55E0-C996-DC48-ED96
/// @file
/// Drives one pin at a time for a limited time, then lets it float.
#pragma once

#include <cstdint>

#include "platform/analog_gate.hpp"
#include "platform/gpio_pin.hpp"
#include "platform/pin_source.hpp"
#include "platform/platform_error.hpp"
#include "platform/probe_request.hpp"

namespace platform {

/// The pin probe. At most one pin is held; the caller passes the time in
/// and calls tick often enough to end the probe.
// uses-cert: stamp GOLD 3484-7137-55EC-6A19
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
    // uses-cert: stamp GOLD F274-2B85-B036-8CD9
    [[nodiscard]] bool busy() const noexcept { return held_ != nullptr; }

private:
    /// When the held pin was driven and for how long.
    // uses-cert: stamp GOLD B601-24BC-B056-68D2
    struct Window {
        /// Time of the start, in milliseconds.
        std::uint32_t startedMs;
        /// Time to hold the pin, in milliseconds.
        std::uint32_t durationMs;
    };

    /// False for a pin of the analog domain that the gate does not yet
    /// allow: driving it would power an unpowered chip.
    [[nodiscard]] bool mayDrive(
        std::uint8_t gpio, std::uint32_t nowMs) const noexcept;

    /// True while the held pin is within its window and may stay driven.
    [[nodiscard]] bool mayStayHeld(std::uint32_t nowMs) const noexcept;

    /// Floats a pin whose drive failed, which may have left the line
    /// driven. Best effort: the caller reports the drive error, which is
    /// the cause, so a failure of the release is not reported.
    static void floatPin(IGpioPin& pin);

    /// Remembers the driven pin, its GPIO and its time window.
    void hold(
        IGpioPin& pin, std::uint8_t gpio, const Window& window) noexcept;

    IPinSource& pins_;
    const AnalogGate& analog_;
    IGpioPin* held_ = nullptr;
    /// GPIO number of the held pin; meaningless while none is held.
    std::uint8_t heldGpio_ = 0;
    Window window_{};
};

}  // namespace platform
