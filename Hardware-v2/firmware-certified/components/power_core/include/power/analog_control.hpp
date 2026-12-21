// uses-cert: stamp-file GOLD D2F2-619C-E712-7FE3
/// @file
/// Explicit command control of the analog domain.
#pragma once

#include <atomic>
#include <cstdint>

#include "platform/analog_gate.hpp"
#include "platform/explicit_command.hpp"
#include "platform/platform_error.hpp"
#include "power/charge_safety.hpp"
#include "power/i_analog_control.hpp"
#include "power/i_analog_preference.hpp"

namespace power {

/// Switches the analog domain with a command token, through the gate only.
/// Nothing is stored here: after a reboot the domain is off until a token
/// powers it.
// uses-cert: stamp GOLD 1E08-0560-9BC1-2EC7
class AnalogControl final : public IAnalogControl {
public:
    /// Takes the gate and the preference, which outlive the control, and the
    /// outcome of the start-up. Switches nothing.
    // uses-cert: stamp GOLD 95F8-D002-6647-19B3
    AnalogControl(platform::AnalogGate& gate, ChargeSafety charge,
                  const IAnalogPreference& preference) noexcept
        : gate_{gate}, charge_{charge}, preference_{preference}
    {
    }

    /// NotPowered when the charging is not safe, without asking the gate;
    /// otherwise the answer of the gate. A refusal is remembered and an
    /// accepted command forgets it. When the command takes the domain from
    /// off to on, its source becomes the origin.
    [[nodiscard]] platform::PlatformStatus turnOn(
        const platform::ExplicitCommand& command,
        std::uint32_t nowMs) override;

    /// Shuts the domain down, whatever the charging or an OTA. The last
    /// refusal is kept.
    [[nodiscard]] platform::PlatformStatus turnOff(
        const platform::ExplicitCommand& command) override;

    [[nodiscard]] AnalogStatus state(std::uint32_t nowMs) const override;

private:
    /// Asks the gate, and records the origin when the domain was off.
    [[nodiscard]] platform::PlatformStatus enableThroughGate(
        const platform::ExplicitCommand& command, std::uint32_t nowMs);

    /// Power of the domain as the gate sees it.
    [[nodiscard]] AnalogState powerAt(std::uint32_t nowMs) const noexcept;

    platform::AnalogGate& gate_;
    ChargeSafety charge_;
    const IAnalogPreference& preference_;
    std::atomic<Refusal> lastRefusal_{Refusal::None};
    std::atomic<PowerOrigin> lastOrigin_{PowerOrigin::None};
};

}  // namespace power
