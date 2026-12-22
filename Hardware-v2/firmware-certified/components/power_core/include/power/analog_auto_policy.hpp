// uses-cert: stamp-file GOLD 9F4B-03D4-5AE4-D5EC
/// @file
/// The conditions of the automatic power-on of the analog domain.
#pragma once

#include <atomic>
#include <cstdint>

#include "platform/analog_gate.hpp"
#include "platform/platform_error.hpp"
#include "power/boot_preset.hpp"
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

/// What the policy reads. The preference, the gate and the latch outlive it.
// uses-cert: stamp GOLD E4EB-2691-81EB-FE93
struct AnalogAutoParts {
    /// The stored automatic power-on preference.
    const IAnalogPreference& preference;
    /// Outcome of the start-up.
    ChargeSafety charge;
    /// The gate, for the OTA lock.
    const platform::AnalogGate& gate;
    /// Verdict of the boot-loop guard.
    GuardState guard;
    /// Whether the boot preset is over.
    const BootPresetLatch& preset;
};

/// Allows the automatic power-on only when the preference is On, the boot
/// finished at least kAnalogAutoDelayMs ago, the charging is safe, no OTA
/// locks the gate and the boot-loop guard is not in alarm. The boot preset
/// also needs the latch armed; an alarm does not. It switches nothing.
// uses-cert: stamp GOLD CDBB-B2FA-6CC9-C1F2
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
        std::uint32_t nowMs) noexcept;

    /// Always false before markBootComplete and once the latch is spent. A
    /// reading taken shortly before the mark is refused, which also refuses
    /// during kStaleReadingMs each time the clock wraps around.
    [[nodiscard]] bool mayAutoEnable(std::uint32_t nowMs) const override;

    /// The same conditions for an alarm, which the latch does not stop.
    [[nodiscard]] bool mayAlarmEnable(std::uint32_t nowMs) const override;

private:
    /// True when the boot completed long enough before the reading.
    [[nodiscard]] bool delayElapsed(std::uint32_t nowMs) const noexcept;

    AnalogAutoParts parts_;
    /// Clock reading of the end of the boot, valid once marked_ is set.
    std::atomic<std::uint32_t> markMs_{0};
    std::atomic<bool> marked_{false};
};

}  // namespace power
