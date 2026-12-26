// uses-cert: stamp-file GOLD 2934-155A-8ADE-702B
/// @file
/// The conditions of the automatic power-on of the analog domain.
#pragma once

#include <atomic>

#include "boot/boot_loop_guard.hpp"
#include "core/point.hpp"
#include "platform/analog_gate.hpp"
#include "platform/platform_error.hpp"
#include "power/battery_state.hpp"
#include "power/boot_preset.hpp"
#include "power/charge_safety.hpp"
#include "power/i_analog_auto_policy.hpp"
#include "power/i_analog_preference.hpp"
#include "power/listening_constants.hpp"

namespace power {

/// What the policy reads. The preference, the gate and the latch outlive it.
// uses-cert: stamp GOLD 1625-62E6-8C9D-7CD7
struct AnalogAutoParts {
    /// The stored automatic power-on preference.
    const IAnalogPreference& preference;
    /// Outcome of the start-up.
    ChargeSafety charge;
    /// The gate, for the OTA lock.
    const platform::AnalogGate& gate;
    /// Verdict of the boot-loop guard.
    boot::GuardAction guard;
    /// Whether the boot preset is over.
    const BootPresetLatch& preset;
    /// The last battery reading, for the power-on of an alarm.
    const BatteryLatch& battery;
    /// Whether the radio comes back by itself after a restart.
    ResumeRule resume{kResumeAfterRestart};
};

/// Allows the automatic power-on only when the preference is On, the boot
/// finished at least kAnalogAutoDelay ago, the charging is safe, no OTA
/// locks the gate and the boot-loop guard is not in alarm. The boot preset
/// also needs the latch armed; an alarm does not. It switches nothing.
// uses-cert: stamp GOLD 5941-60A8-7D9A-C604
class AnalogAutoPolicy final : public IAnalogAutoPolicy {
public:
    /// Takes what it reads, without touching it.
    // uses-cert: stamp GOLD EFB3-29C3-70A1-7143
    explicit AnalogAutoPolicy(const AnalogAutoParts& parts) noexcept
        : parts_{parts}
    {
    }

    /// Records that the boot is complete: the composition calls it once,
    /// after step 5. Later calls keep the first time. Never fails.
    [[nodiscard]] platform::PlatformStatus markBootComplete(
        core::Instant<core::ms> now) noexcept;

    /// Always false before markBootComplete, once the latch is spent, with
    /// the domain already powered (the latch is then kept) and under
    /// ResumeRule::StayOff. A reading taken before the mark is refused.
    [[nodiscard]] bool mayAutoEnable(
        core::Instant<core::ms> now) const override;

    /// The same conditions for an alarm, which the latch does not stop.
    [[nodiscard]] bool mayAlarmEnable(
        core::Instant<core::ms> now) const override;

    /// The power-on of an active alarm, which is the preset of the user:
    /// the same conditions as mayAlarmEnable without the preference, and a
    /// battery that reads Normal (not Unknown, Low or Critical).
    [[nodiscard]] bool mayAlarmPowerOn(
        core::Instant<core::ms> now) const override;

private:
    /// The conditions of every automatic power-on: the delay after the
    /// boot, a safe charge, no OTA on the gate and the guard not in alarm.
    [[nodiscard]] bool startAllows(core::Instant<core::ms> now) const;

    /// True when the boot completed long enough before the reading.
    [[nodiscard]] bool delayElapsed(
        core::Instant<core::ms> now) const noexcept;

    AnalogAutoParts parts_;
    /// Clock reading of the end of the boot, valid once marked_ is set.
    std::atomic<core::Instant<core::ms>> mark_{
        core::Instant<core::ms>{core::Delay<core::ms>{0}}};
    std::atomic<bool> marked_{false};
};

}  // namespace power
