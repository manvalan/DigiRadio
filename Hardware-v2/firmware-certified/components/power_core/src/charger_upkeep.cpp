// uses-cert: stamp-file GOLD 1E98-5B6D-AE40-7098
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

// uses-cert: stamp GOLD 961B-3D91-D37E-E893
platform::PlatformStatus ChargerUpkeep::tick(
    const std::optional<FaultReading>& faults, core::Instant<core::ms> now)
{
    const platform::PlatformStatus kept = safeguard(faults, now);
    noteLimit();
    return kept;
}

// uses-cert: stamp GOLD 21DB-A1BD-FD24-912F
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

// uses-cert: stamp GOLD 9542-B454-0BD9-A81D
const ChargeSafety& ChargerUpkeep::safety() const noexcept
{
    return safety_;
}

// uses-cert: stamp GOLD 348E-E749-C9D9-92A7
ReapplyCount ChargerUpkeep::reapplied() const noexcept
{
    return reapplied_;
}

std::optional<core::Voltage<core::mV>>
// uses-cert: stamp GOLD 9605-442B-5FD7-527F
ChargerUpkeep::limitRead() const noexcept
{
    return limitRead_;
}

// uses-cert: stamp GOLD A130-3AF6-CCD4-1A57
void ChargerUpkeep::noteLimit()
{
    const auto read = charger_.chargeVoltageLimit();
    limitRead_.reset();
    if (read.has_value()) {
        limitRead_ = *read;
    }
}

// uses-cert: stamp GOLD 28FA-C710-EA44-2302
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

// uses-cert: stamp GOLD FE5F-F4DE-856C-5D32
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

// uses-cert: stamp GOLD 655D-9FA3-D95C-D79F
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

// uses-cert: stamp GOLD E6C1-669F-EBEA-A088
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
