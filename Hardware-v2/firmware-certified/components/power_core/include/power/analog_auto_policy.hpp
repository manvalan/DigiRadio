// uses-cert: stamp-file GOLD 7629-6298-FD82-B449
/// @file
/// The conditions of the automatic power-on of the analog domain.
#pragma once

#include <atomic>
#include <cstdint>

#include "platform/analog_gate.hpp"
#include "platform/platform_error.hpp"
#include "power/charge_safety.hpp"
#include "power/i_analog_auto_policy.hpp"
#include "power/i_analog_preference.hpp"

namespace power {

/// Verdict of the boot-loop guard, as the composition reads it at boot.
enum class GuardState : std::uint8_t {
    /// The boot is a normal one.
    Normal,
    /// Too many abnormal resets in a row.
    Alarm,
};

/// Allows the automatic power-on only when the preference is On, the boot
/// finished at least kAnalogAutoDelayMs ago, the charging is safe, no OTA
/// locks the gate and the boot-loop guard is not in alarm. It switches
/// nothing.
// uses-cert: stamp GOLD 0493-2E1D-7D4A-B375
class AnalogAutoPolicy final : public IAnalogAutoPolicy {
public:
    /// Takes the preference and the gate, which outlive the policy, the
    /// outcome of the start-up and the verdict of the guard.
    // uses-cert: stamp GOLD DEA6-494E-FD76-68A1
    AnalogAutoPolicy(const IAnalogPreference& preference, ChargeSafety charge,
                     const platform::AnalogGate& gate,
                     GuardState guard) noexcept
        : preference_{preference}, charge_{charge}, gate_{gate}, guard_{guard}
    {
    }

    /// Records that the boot is complete: the composition calls it once,
    /// after step 5. Later calls keep the first time. Never fails.
    [[nodiscard]] platform::PlatformStatus markBootComplete(
        std::uint32_t nowMs) noexcept;

    /// Always false before markBootComplete. A reading taken shortly before
    /// the mark is refused, which also refuses during kStaleReadingMs each
    /// time the clock wraps around.
    [[nodiscard]] bool mayAutoEnable(std::uint32_t nowMs) const override;

private:
    /// True when the boot completed long enough before the reading.
    [[nodiscard]] bool delayElapsed(std::uint32_t nowMs) const noexcept;

    const IAnalogPreference& preference_;
    ChargeSafety charge_;
    const platform::AnalogGate& gate_;
    GuardState guard_;
    /// Clock reading of the end of the boot, valid once marked_ is set.
    std::atomic<std::uint32_t> markMs_{0};
    std::atomic<bool> marked_{false};
};

}  // namespace power
