// uses-cert: stamp-file GOLD 68EA-57BF-858D-97B5
/// @file
/// Keeps the safe configuration of the charger for the whole run.
#pragma once

#include <optional>

#include "core/point.hpp"
#include "core/quantity.hpp"
#include "platform/platform_error.hpp"
#include "power/bq25896.hpp"
#include "power/charge_decision.hpp"
#include "power/charge_limit.hpp"
#include "power/charge_safety.hpp"
#include "power/charger_status.hpp"

namespace power {

/// Writes the safe configuration again when the chip has lost it: an
/// expired watchdog in the latched faults, or any safe field that no longer
/// reads as written (a reset of the chip puts 2048 mA and the charge back).
/// After a failed start-up of an identified BQ25896 it tries a new one
/// every kSafetyRetry, the first kSafetyRetry after its first round. Every new
/// start-up turns the charge off first. It runs in the power task.
// uses-cert: stamp GOLD 03DE-FC75-6C6C-2947
class ChargerUpkeep {
public:
    /// Takes the charger, the limit of its start-up and how it ended.
    // uses-cert: stamp GOLD EE4C-B222-5A6C-2738
    ChargerUpkeep(Bq25896& charger, const ChargeLimit& limit,
                  const ChargeSafety& start) noexcept
        : charger_{charger}, limit_{limit}, safety_{start}
    {
    }

    /// One round, with the faults the round read (nothing after a failed
    /// read). Returns the error of the audit or of the new start-up.
    [[nodiscard]] platform::PlatformStatus tick(
        const std::optional<FaultReading>& faults,
        core::Instant<core::ms> now);

    /// How the latest start-up ended.
    [[nodiscard]] const ChargeSafety& safety() const noexcept;

    /// New start-ups so far.
    [[nodiscard]] ReapplyCount reapplied() const noexcept;

    /// The charge voltage limit read back at the end of the latest round;
    /// nothing before the first one or when it could not be read.
    [[nodiscard]] std::optional<core::Voltage<core::mV>> limitRead()
        const noexcept;

private:
    /// The round of tick(), before the limit is read back.
    [[nodiscard]] platform::PlatformStatus safeguard(
        const std::optional<FaultReading>& faults,
        core::Instant<core::ms> now);

    /// Reads REG06 back for the report.
    void noteLimit();

    /// A new start-up once kSafetyRetry has passed since the last try.
    [[nodiscard]] platform::PlatformStatus retry(core::Instant<core::ms> now);

    /// The audit, and a new start-up when it says the chip lost the
    /// configuration.
    [[nodiscard]] platform::PlatformStatus keep(
        const std::optional<FaultReading>& faults);

    /// A new start-up, counted, whose outcome becomes the safety.
    [[nodiscard]] platform::PlatformStatus reapply();

    /// Turns the charge off, then writes the safe configuration again.
    [[nodiscard]] platform::PlatformResult<StartupReport> restart();

    Bq25896& charger_;
    ChargeLimit limit_;
    ChargeSafety safety_;
    /// When the last retry ran; empty before the first.
    std::optional<core::Instant<core::ms>> lastRetry_{};
    ReapplyCount reapplied_{0};
    std::optional<core::Voltage<core::mV>> limitRead_{};
};

}  // namespace power
