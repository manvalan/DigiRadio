// uses-cert: stamp-file GOLD 08E1-5311-DBF8-9B0E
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
// uses-cert: stamp GOLD B45F-4B5D-D74B-1E85
BootIdentity bootIdentityOf(ChargerIdentity identity) noexcept
{
    return identity == ChargerIdentity::Confirmed
        ? BootIdentity::Identified
        : BootIdentity::NotIdentified;
}

/// The charge current of the limit as a field of REG04.
// uses-cert: stamp GOLD C345-FAB7-3414-3DEA
constexpr FieldWrite currentField(const ChargeLimit& limit) noexcept
{
    return FieldWrite::within(kRegChargeCurrent, kIchgMask, limit.ichgCode());
}

/// Writes each field of the charge profile, in order, each read back.
/// Stops at the first failure.
// uses-cert: stamp GOLD 67E4-75AE-9F6E-B2F3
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
// uses-cert: stamp GOLD 6ED9-95E9-3016-EC2A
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
// uses-cert: stamp GOLD 5BD5-F5B6-A403-B1A4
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
// uses-cert: stamp GOLD 9435-3AC7-4780-E239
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

// uses-cert: stamp GOLD E798-8D49-3714-028F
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

// uses-cert: stamp GOLD DA52-A695-AD15-C36D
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

// uses-cert: stamp GOLD 78AF-F0BB-66FD-A0B6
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

// uses-cert: stamp GOLD A4AA-7270-B85F-5467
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

// uses-cert: stamp GOLD F820-0203-8902-8202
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

// uses-cert: stamp GOLD 81B8-0C9C-0D07-AA81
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
// uses-cert: stamp GOLD 9D5D-AC69-E821-F536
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

// uses-cert: stamp GOLD 4D4F-C764-91DF-B9CF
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
