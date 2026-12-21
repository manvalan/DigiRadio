// uses-cert: stamp-file GOLD AF5A-A9FD-C165-35DC
/// @file
/// Explicit command control of the analog domain.
#pragma once

#include <cstdint>

#include "platform/analog_gate.hpp"
#include "platform/explicit_command.hpp"
#include "platform/platform_error.hpp"
#include "power/charge_safety.hpp"
#include "power/i_analog_control.hpp"

namespace power {

/// Switches the analog domain on a person's command, through the gate only.
/// Nothing is stored: after a reboot the domain is off until a new command.
// uses-cert: stamp GOLD 3F57-D9F6-90F7-8C9F
class AnalogControl final : public IAnalogControl {
public:
    /// Takes the gate, which outlives the control, and the outcome of the
    /// start-up. Switches nothing.
    // uses-cert: stamp GOLD 41F9-184A-54C5-F3CA
    AnalogControl(platform::AnalogGate& gate, ChargeSafety charge) noexcept
        : gate_{gate}, charge_{charge}
    {
    }

    /// NotPowered when the charging is not safe, without asking the gate;
    /// otherwise the answer of the gate. A refusal is remembered and an
    /// accepted command forgets it.
    [[nodiscard]] platform::PlatformStatus turnOn(
        const platform::ExplicitCommand& command,
        std::uint32_t nowMs) override;

    /// Shuts the domain down, whatever the charging or an OTA. The last
    /// refusal is kept.
    [[nodiscard]] platform::PlatformStatus turnOff(
        const platform::ExplicitCommand& command) override;

    [[nodiscard]] AnalogStatus state(std::uint32_t nowMs) const override;

private:
    /// Power of the domain as the gate sees it.
    [[nodiscard]] AnalogState powerAt(std::uint32_t nowMs) const noexcept;

    platform::AnalogGate& gate_;
    ChargeSafety charge_;
    Refusal lastRefusal_{Refusal::None};
};

}  // namespace power
