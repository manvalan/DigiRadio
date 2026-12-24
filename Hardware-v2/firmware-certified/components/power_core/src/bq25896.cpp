// uses-cert: stamp-file GOLD EF28-DBB1-BFB3-9A71
/// @file
/// Safe charge configuration of the BQ25896.
#include "power/bq25896.hpp"

#include <array>
#include <span>

#include "power/bq25896_registers.hpp"
#include "power/charge_profile.hpp"

namespace power {

namespace {

/// CHG_CONFIG cleared: the charger does not charge.
constexpr FieldWrite kChargeOff = FieldWrite::within(
    kRegPowerOnConfig, kChargeEnableBit, ChargerByte{0});

/// The watchdog timer disabled.
constexpr FieldWrite kWatchdogOff = FieldWrite::within(
    kRegTimerControl, kWatchdogMask,
    ChargerByte{kWatchdogDisabledCode << kWatchdogShift});

/// What the identity says about the start that has just ended.
// uses-cert: stamp GOLD C43F-E4E0-55E9-8075
BootIdentity bootIdentityOf(ChargerIdentity identity) noexcept
{
    return identity == ChargerIdentity::Confirmed
        ? BootIdentity::Identified
        : BootIdentity::NotIdentified;
}

/// The charge current of the limit as a field of REG04.
// uses-cert: stamp GOLD 1A5D-37E2-1538-8D82
constexpr FieldWrite currentField(const ChargeLimit& limit) noexcept
{
    return FieldWrite::within(kRegChargeCurrent, kIchgMask, limit.ichgCode());
}

/// Writes each field of the charge profile, in order, each read back.
/// Stops at the first failure.
// uses-cert: stamp GOLD 3209-1C49-8AAB-471A
platform::PlatformStatus applyProfile(Bq25896Io& io)
{
    for (const FieldWrite& field : kChargeProfile) {
        const platform::PlatformStatus done = io.update(field);
        if (!done.has_value()) {
            return done;
        }
    }
    return {};
}

/// Changed at the first field the chip does not hold; reads only.
// uses-cert: stamp GOLD A22C-4DA6-CC6B-16F9
platform::PlatformResult<SettingsAudit> auditFields(
    Bq25896Io& io, std::span<const FieldWrite> fields)
{
    for (const FieldWrite& field : fields) {
        const auto match = io.compare(field);
        if (!match.has_value()) {
            return std::unexpected(match.error());
        }
        if (*match == FieldMatch::Differs) {
            return SettingsAudit::Changed;
        }
    }
    return SettingsAudit::Intact;
}

/// Reads REG0C twice: the latched faults, then the present ones.
// uses-cert: stamp GOLD F343-8790-84A8-355C
platform::PlatformResult<FaultReading> readFaults(Bq25896Io& io)
{
    const auto latched = io.read(kRegFault);
    if (!latched.has_value()) {
        return std::unexpected(latched.error());
    }
    const auto current = io.read(kRegFault);
    if (!current.has_value()) {
        return std::unexpected(current.error());
    }
    return FaultReading{FaultSet{*latched}, FaultSet{*current}};
}

/// Reads REG0C once and describes it.
// uses-cert: stamp GOLD CA7E-706B-F7B9-B457
platform::PlatformResult<StartupReport> readStartupReport(
    Bq25896Io& io)
{
    const auto faults = io.read(kRegFault);
    if (!faults.has_value()) {
        return std::unexpected(faults.error());
    }
    const FaultSet latched{*faults};
    const WatchdogHistory watchdog = latched.watchdog() == FaultState::Raised
        ? WatchdogHistory::Expired
        : WatchdogHistory::NotExpired;
    return StartupReport{watchdog, latched};
}

}  // namespace

// uses-cert: stamp GOLD 339F-591C-C9FA-3B62
platform::PlatformResult<StartupReport> Bq25896::configureSafeCharge(
    const ChargeLimit& limit)
{
    const auto report = applySafeCharge(limit);
    BootIdentity pending = BootIdentity::Pending;
    // Only the first start is kept: the exchange fails on the later ones.
    bootIdentity_.compare_exchange_strong(pending,
                                          bootIdentityOf(io_.identity()));
    return report;
}

// uses-cert: stamp GOLD 661B-F87C-EAAC-54EF
platform::PlatformResult<StartupReport> Bq25896::applySafeCharge(
    const ChargeLimit& limit)
{
    platform::PlatformStatus applied = applySafeSettings(limit);
    if (applied.has_value()) {
        const auto report = readStartupReport(io_);
        if (report.has_value()) {
            return report;
        }
        applied = std::unexpected(report.error());
    }
    // Charging must be off after any failure. The outcome of this write is
    // dropped on purpose: the first error is the one that explains.
    (void)io_.update(kChargeOff);
    return std::unexpected(applied.error());
}

// uses-cert: stamp GOLD 86DA-186E-7C80-07FD
platform::PlatformResult<ChargerStatus> Bq25896::status()
{
    const platform::PlatformStatus known = io_.confirmIdentity();
    if (!known.has_value()) {
        return std::unexpected(known.error());
    }
    const auto state = io_.read(kRegStatus);
    if (!state.has_value()) {
        return std::unexpected(state.error());
    }
    if ((state->value() & kStatusFixedOneBit.value()) == 0) {
        return std::unexpected(platform::PlatformError::Driver);
    }
    const auto faults = readFaults(io_);
    if (!faults.has_value()) {
        return std::unexpected(faults.error());
    }
    return decodeStatus(*state, *faults);
}

// uses-cert: stamp GOLD 8820-F822-A0BC-B884
platform::PlatformStatus Bq25896::setCharge(ChargeEnable enable)
{
    const platform::PlatformStatus safe = enable == ChargeEnable::Enabled
        ? verifyChargeLimits()
        : platform::PlatformStatus{};
    const bool charge = safe.has_value() && enable == ChargeEnable::Enabled;
    const FieldWrite wanted = FieldWrite::within(
        kRegPowerOnConfig, kChargeEnableBit,
        charge ? kChargeEnableBit : ChargerByte{0});
    platform::PlatformStatus kept = io_.verify(wanted);
    if (!kept.has_value()) {
        kept = io_.update(wanted);
    }
    return safe.has_value() ? kept : safe;
}

// uses-cert: stamp GOLD F510-44B1-2294-F5DC
platform::PlatformStatus Bq25896::applySafeSettings(const ChargeLimit& limit)
{
    const FieldWrite current = currentField(limit);
    platform::PlatformStatus status = io_.update(current);
    if (status.has_value()) {
        status = io_.update(kChargeOff);
    }
    if (status.has_value()) {
        status = io_.update(kWatchdogOff);
    }
    if (status.has_value()) {
        status = io_.verify(current);
    }
    if (status.has_value()) {
        status = io_.verify(kChargeOff);
    }
    if (status.has_value()) {
        status = applyProfile(io_);
    }
    return status;
}

// uses-cert: stamp GOLD F675-F061-67F1-4E63
platform::PlatformResult<SettingsAudit> Bq25896::auditSafeSettings(
    const ChargeLimit& limit)
{
    const platform::PlatformStatus known = io_.confirmIdentity();
    if (!known.has_value()) {
        return std::unexpected(known.error());
    }
    const std::array<FieldWrite, 2> limits{currentField(limit),
                                           kWatchdogOff};
    const auto first = auditFields(io_, limits);
    if (!first.has_value() || *first == SettingsAudit::Changed) {
        return first;
    }
    return auditFields(io_, kChargeProfile);
}

platform::PlatformResult<core::Voltage<core::mV>>
// uses-cert: stamp GOLD B42C-16BD-4297-3E61
Bq25896::chargeVoltageLimit()
{
    const platform::PlatformStatus known = io_.confirmIdentity();
    if (!known.has_value()) {
        return std::unexpected(known.error());
    }
    const auto held = io_.read(kRegChargeVoltage);
    if (!held.has_value()) {
        return std::unexpected(held.error());
    }
    const int code = (held->value() & kChargeVoltageMask.value()) >>
        kChargeVoltageShift;
    return kChargeVoltageBase + kChargeVoltageStep * code;
}

// uses-cert: stamp GOLD 4929-7785-6D0B-222D
platform::PlatformStatus Bq25896::verifyChargeLimits()
{
    const auto current = io_.read(kRegChargeCurrent);
    if (!current.has_value()) {
        return std::unexpected(current.error());
    }
    if ((current->value() & kIchgMask.value()) > kMaxChargeCode) {
        return std::unexpected(platform::PlatformError::Driver);
    }
    return io_.verify(kWatchdogOff);
}

}  // namespace power
