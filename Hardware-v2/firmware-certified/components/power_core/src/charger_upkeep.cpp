// uses-cert: stamp-file GOLD 7209-5C43-CAE4-A5A2
/// @file
/// Keeps the safe configuration of the charger for the whole run.

#include "power/charger_upkeep.hpp"

#include "power/power_constants.hpp"

namespace power {

namespace {

/// Whether the latched faults say the watchdog expired, which puts the
/// registers back at their defaults (p.32).
// uses-cert: stamp GOLD 1978-D70D-45FB-91DF
bool watchdogExpired(const std::optional<FaultReading>& faults) noexcept
{
    return faults.has_value() &&
        faults->latched.watchdog() == FaultState::Raised;
}

}  // namespace

// uses-cert: stamp GOLD 8DC2-7565-D633-1AFE
platform::PlatformStatus ChargerUpkeep::tick(
    const std::optional<FaultReading>& faults, core::Instant<core::ms> now)
{
    const auto failure = safety_.failure();
    if (!failure.has_value()) {
        return keep(faults);
    }
    // A part that REG14 did not name at the start is never charged, so a
    // new start-up would change nothing.
    if (charger_.bootIdentity() != BootIdentity::Identified) {
        return std::unexpected(*failure);
    }
    return retry(now);
}

// uses-cert: stamp GOLD 3C1C-87A1-8FFF-0BCC
const ChargeSafety& ChargerUpkeep::safety() const noexcept
{
    return safety_;
}

// uses-cert: stamp GOLD 217C-E9F5-5146-4AE4
ReapplyCount ChargerUpkeep::reapplied() const noexcept
{
    return reapplied_;
}

// uses-cert: stamp GOLD D9C2-F92A-6D4B-40C4
platform::PlatformStatus ChargerUpkeep::retry(core::Instant<core::ms> now)
{
    // The first round only starts the wait. A clock that went back counts
    // as due: the retry is never lost.
    if (!lastRetry_.has_value()) {
        lastRetry_ = now;
    }
    if (now >= *lastRetry_ && now - *lastRetry_ < kSafetyRetry) {
        return std::unexpected(*safety_.failure());
    }
    lastRetry_ = now;
    return reapply();
}

// uses-cert: stamp GOLD 24E6-EA75-A7AC-B68D
platform::PlatformStatus ChargerUpkeep::keep(
    const std::optional<FaultReading>& faults)
{
    if (watchdogExpired(faults)) {
        return reapply();
    }
    const auto audit = charger_.auditSafeSettings(limit_);
    if (!audit.has_value()) {
        return std::unexpected(audit.error());
    }
    return *audit == SettingsAudit::Changed ? reapply()
                                            : platform::PlatformStatus{};
}

// uses-cert: stamp GOLD EA8F-F976-B3F8-68B1
platform::PlatformStatus ChargerUpkeep::reapply()
{
    const auto report = restart();
    safety_ = ChargeSafety::fromBoot(report);
    reapplied_ = ReapplyCount{reapplied_.value() + 1};
    if (!report.has_value()) {
        return std::unexpected(report.error());
    }
    return {};
}

// uses-cert: stamp GOLD 2E1A-F249-2822-AAB4
platform::PlatformResult<StartupReport> ChargerUpkeep::restart()
{
    // The charge goes off before any other write, so a charger that lost
    // its limit never charges at the reset current while it is rewritten.
    const platform::PlatformStatus off =
        charger_.setCharge(ChargeEnable::Disabled);
    if (!off.has_value()) {
        return std::unexpected(off.error());
    }
    return charger_.configureSafeCharge(limit_);
}

}  // namespace power
