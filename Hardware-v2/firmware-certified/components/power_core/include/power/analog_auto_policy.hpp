// uses-cert: stamp-file GOLD B36C-2850-C9E9-8D55
/// @file
/// The conditions of the automatic power-on of the analog domain.
#pragma once

#include <atomic>

#include "boot/boot_loop_guard.hpp"
#include "core/point.hpp"
#include "platform/analog_gate.hpp"
#include "platform/platform_error.hpp"
#include "power/boot_preset.hpp"
#include "power/charge_safety.hpp"
#include "power/i_analog_auto_policy.hpp"
#include "power/i_analog_preference.hpp"
#include "power/listening_constants.hpp"

namespace power {

/// What the policy reads. The preference, the gate and the latch outlive it.
// uses-cert: stamp GOLD B08C-3642-432E-449B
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
    /// Whether the radio comes back by itself after a restart.
    ResumeRule resume{kResumeAfterRestart};
};

/// Allows the automatic power-on only when the preference is On, the boot
/// finished at least kAnalogAutoDelay ago, the charging is safe, no OTA
/// locks the gate and the boot-loop guard is not in alarm. The boot preset
/// also needs the latch armed; an alarm does not. It switches nothing.
// uses-cert: stamp GOLD FC50-690F-09D0-4CC9
class AnalogAutoPolicy final : public IAnalogAutoPolicy {
public:
    /// Takes what it reads, without touching it.
    // uses-cert: stamp GOLD 2D77-604A-B197-D4D9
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

private:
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
