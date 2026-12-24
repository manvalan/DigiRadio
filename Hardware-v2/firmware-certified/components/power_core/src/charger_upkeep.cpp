// uses-cert: stamp-file GOLD 258C-0246-750D-CA51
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

// uses-cert: stamp GOLD 67A1-BE1F-3B49-13D6
platform::PlatformStatus ChargerUpkeep::tick(
    const std::optional<FaultReading>& faults, core::Instant<core::ms> now)
{
    const platform::PlatformStatus kept = safeguard(faults, now);
    noteLimit();
    return kept;
}

// uses-cert: stamp GOLD FC24-58FB-D668-AC3B
platform::PlatformStatus ChargerUpkeep::safeguard(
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

// uses-cert: stamp GOLD B166-7ACA-5234-98F8
const ChargeSafety& ChargerUpkeep::safety() const noexcept
{
    return safety_;
}

// uses-cert: stamp GOLD CBEA-8C65-1F5E-EAD7
ReapplyCount ChargerUpkeep::reapplied() const noexcept
{
    return reapplied_;
}

std::optional<core::Voltage<core::mV>>
// uses-cert: stamp GOLD 5CA7-03C1-3568-988C
ChargerUpkeep::limitRead() const noexcept
{
    return limitRead_;
}

// uses-cert: stamp GOLD C0D9-4823-F2AA-2B4A
void ChargerUpkeep::noteLimit()
{
    const auto read = charger_.chargeVoltageLimit();
    limitRead_.reset();
    if (read.has_value()) {
        limitRead_ = *read;
    }
}

// uses-cert: stamp GOLD E34B-76D0-E046-4A9A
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

// uses-cert: stamp GOLD 4566-41BC-0D59-3DE7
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

// uses-cert: stamp GOLD 061E-FD62-8875-F195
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

// uses-cert: stamp GOLD 0839-5C86-AD93-1A32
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
