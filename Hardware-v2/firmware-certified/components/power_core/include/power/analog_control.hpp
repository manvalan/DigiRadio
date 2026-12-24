// uses-cert: stamp-file GOLD 68AF-B832-7FA3-57F9
/// @file
/// Explicit command control of the analog domain.
#pragma once

#include <atomic>
#include <mutex>

#include "core/point.hpp"
#include "platform/analog_gate.hpp"
#include "platform/explicit_command.hpp"
#include "platform/platform_error.hpp"
#include "power/battery_state.hpp"
#include "power/boot_preset.hpp"
#include "power/charge_safety.hpp"
#include "power/i_analog_control.hpp"
#include "power/i_analog_preference.hpp"

namespace power {

/// What the control reads before a power-on. All of it outlives it.
// uses-cert: stamp GOLD 5F23-5CC8-D2B4-85DD
struct PresetSources {
    /// The stored automatic power-on preference.
    const IAnalogPreference& preference;
    /// Whether the boot preset is over.
    BootPresetLatch& latch;
    /// Whether a critical battery holds the domain off.
    const BatteryLatch& battery;
};

/// Switches the analog domain with a command token, through the gate only.
/// Nothing is stored here: after a reboot the domain is off until a token
/// powers it. Any task may command it: a command and its check of the boot
/// preset run as one.
// uses-cert: stamp GOLD 8486-6463-365B-3C22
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

    /// NotPowered when the charging is not safe, BatteryCritical while the
    /// battery holds the domain off and Denied for the boot preset once it
    /// is over, all without asking the gate; otherwise the
    /// answer of the gate. A boot preset that succeeds is over. A refusal
    /// is remembered and an accepted command forgets it. When the command
    /// takes the domain from off to on, its source becomes the origin.
    [[nodiscard]] platform::PlatformStatus turnOn(
        const platform::ExplicitCommand& command,
        core::Instant<core::ms> now) override;

    /// Shuts the domain down, whatever the charging or an OTA. From a
    /// person or the idle switch-off it also ends the boot preset, even
    /// before the boot is over.
    /// The last refusal is kept.
    [[nodiscard]] platform::PlatformStatus turnOff(
        const platform::ExplicitCommand& command) override;

    [[nodiscard]] AnalogStatus state(
        core::Instant<core::ms> now) const override;

private:
    /// What stops this source before the gate is asked; None when nothing.
    [[nodiscard]] Refusal barrierTo(
        platform::CommandSource source) const noexcept;

    /// Asks the gate; on success records the origin when the domain was
    /// off, and ends the boot preset when it is the source.
    [[nodiscard]] platform::PlatformStatus enableThroughGate(
        const platform::ExplicitCommand& command,
        core::Instant<core::ms> now);

    /// Power of the domain as the gate sees it.
    [[nodiscard]] AnalogState powerAt(
        core::Instant<core::ms> now) const noexcept;

    platform::AnalogGate& gate_;
    ChargeSafety charge_;
    PresetSources preset_;
    std::atomic<Refusal> lastRefusal_{Refusal::None};
    std::atomic<PowerOrigin> lastOrigin_{PowerOrigin::None};
    /// Held by turnOn and turnOff, taken before the lock of the gate.
    std::mutex commands_;
};

}  // namespace power
