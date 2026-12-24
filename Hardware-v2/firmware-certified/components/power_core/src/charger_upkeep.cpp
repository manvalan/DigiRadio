// uses-cert: stamp-file GOLD B7D1-B3B8-C059-0006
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

// uses-cert: stamp GOLD D9FB-93EA-60A5-BA32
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

// uses-cert: stamp GOLD 3E84-8CDE-F84A-F72D
const ChargeSafety& ChargerUpkeep::safety() const noexcept
{
    return safety_;
}

// uses-cert: stamp GOLD 11F3-0076-7799-5A4A
ReapplyCount ChargerUpkeep::reapplied() const noexcept
{
    return reapplied_;
}

// uses-cert: stamp GOLD D83D-34EE-9CE1-5B2C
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

// uses-cert: stamp GOLD BC4D-D58D-B916-2E78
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

// uses-cert: stamp GOLD E8D4-F929-E5B4-8B9A
platform::PlatformStatus ChargerUpkeep::reapply()
{
    const auto report = charger_.configureSafeCharge(limit_);
    safety_ = ChargeSafety::fromBoot(report);
    reapplied_ = ReapplyCount{reapplied_.value() + 1};
    if (!report.has_value()) {
        return std::unexpected(report.error());
    }
    return {};
}

}  // namespace power
