// uses-cert: stamp-file GOLD 278F-9371-B0D6-725A
/// @file
/// Keeps the safe configuration of the charger for the whole run.

#include "power/charger_upkeep.hpp"

#include "power/power_constants.hpp"

namespace power {

namespace {

/// Whether the latched faults say the watchdog expired, which puts the
/// registers back at their defaults (p.32).
// uses-cert: stamp GOLD DE59-0350-5E89-470C
bool watchdogExpired(const std::optional<FaultReading>& faults) noexcept
{
    return faults.has_value() &&
        faults->latched.watchdog() == FaultState::Raised;
}

}  // namespace

// uses-cert: stamp GOLD AEA6-EE5A-8A1A-D706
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

// uses-cert: stamp GOLD 3932-004A-7EDB-7E7D
const ChargeSafety& ChargerUpkeep::safety() const noexcept
{
    return safety_;
}

// uses-cert: stamp GOLD EE18-59F0-C8C3-F16D
ReapplyCount ChargerUpkeep::reapplied() const noexcept
{
    return reapplied_;
}

// uses-cert: stamp GOLD 33F8-3633-A71E-203B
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

// uses-cert: stamp GOLD 927C-998A-3A28-7E1F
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

// uses-cert: stamp GOLD F25D-9E6C-908C-A7BF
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

// uses-cert: stamp GOLD 968E-10A2-7C55-C3A5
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
