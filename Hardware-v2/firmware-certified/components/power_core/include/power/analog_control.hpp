// uses-cert: stamp-file GOLD 1595-4652-DCD5-115C
/// @file
/// Explicit command control of the analog domain.
#pragma once

#include <atomic>
#include <cstdint>
#include <mutex>

#include "platform/analog_gate.hpp"
#include "platform/explicit_command.hpp"
#include "platform/platform_error.hpp"
#include "power/boot_preset.hpp"
#include "power/charge_safety.hpp"
#include "power/i_analog_control.hpp"
#include "power/i_analog_preference.hpp"

namespace power {

/// What the control knows about the stored preference. Both outlive it.
// uses-cert: stamp GOLD 37C0-94AE-9FF9-0478
struct PresetSources {
    /// The stored automatic power-on preference.
    const IAnalogPreference& preference;
    /// Whether the boot preset is over.
    BootPresetLatch& latch;
};

/// Switches the analog domain with a command token, through the gate only.
/// Nothing is stored here: after a reboot the domain is off until a token
/// powers it. Any task may command it: a command and its check of the boot
/// preset run as one.
// uses-cert: stamp GOLD 4AED-B74A-D760-3A5E
class AnalogControl final : public IAnalogControl {
public:
    /// Takes the gate, which outlives the control, the outcome of the
    /// start-up, and the preference with the latch of the boot preset.
    /// Switches nothing.
    // uses-cert: stamp GOLD 8CFE-03D3-F4A3-F131
    AnalogControl(platform::AnalogGate& gate, ChargeSafety charge,
                  const PresetSources& preset) noexcept
        : gate_{gate}, charge_{charge}, preset_{preset}
    {
    }

    /// NotPowered when the charging is not safe and Denied for the boot
    /// preset once it is over, both without asking the gate; otherwise the
    /// answer of the gate. A boot preset that succeeds is over. A refusal
    /// is remembered and an accepted command forgets it. When the command
    /// takes the domain from off to on, its source becomes the origin.
    [[nodiscard]] platform::PlatformStatus turnOn(
        const platform::ExplicitCommand& command,
        std::uint32_t nowMs) override;

    /// Shuts the domain down, whatever the charging or an OTA. From a
    /// person it also ends the boot preset, even before the boot is over.
    /// The last refusal is kept.
    [[nodiscard]] platform::PlatformStatus turnOff(
        const platform::ExplicitCommand& command) override;

    [[nodiscard]] AnalogStatus state(std::uint32_t nowMs) const override;

private:
    /// What stops this source before the gate is asked; None when nothing.
    [[nodiscard]] Refusal barrierTo(
        platform::CommandSource source) const noexcept;

    /// Asks the gate; on success records the origin when the domain was
    /// off, and ends the boot preset when it is the source.
    [[nodiscard]] platform::PlatformStatus enableThroughGate(
        const platform::ExplicitCommand& command, std::uint32_t nowMs);

    /// Power of the domain as the gate sees it.
    [[nodiscard]] AnalogState powerAt(std::uint32_t nowMs) const noexcept;

    platform::AnalogGate& gate_;
    ChargeSafety charge_;
    PresetSources preset_;
    std::atomic<Refusal> lastRefusal_{Refusal::None};
    std::atomic<PowerOrigin> lastOrigin_{PowerOrigin::None};
    /// Held by turnOn and turnOff, taken before the lock of the gate.
    std::mutex commands_;
};

}  // namespace power
