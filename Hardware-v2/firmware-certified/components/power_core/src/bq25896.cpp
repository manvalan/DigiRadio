// uses-cert: stamp-file GOLD 7EC0-237B-8BE8-58EA
/// @file
/// Safe charge configuration of the BQ25896.
#include "power/bq25896.hpp"

#include "power/bq25896_registers.hpp"

namespace power {

namespace {

/// CHG_CONFIG cleared: the charger does not charge.
constexpr FieldWrite kChargeOff = FieldWrite::within(
    kRegPowerOnConfig, kChargeEnableBit, ChargerByte{0});

/// The watchdog timer disabled.
constexpr FieldWrite kWatchdogOff = FieldWrite::within(
    kRegTimerControl, kWatchdogMask,
    ChargerByte{kWatchdogDisabledCode << kWatchdogShift});

/// The lowest system voltage of the board.
constexpr FieldWrite kSafeSysMinField = FieldWrite::within(
    kRegPowerOnConfig, kSysMinMask,
    ChargerByte{kSafeSysMinCode << kSysMinShift});

/// What the identity says about the start that has just ended.
// uses-cert: stamp GOLD C43F-E4E0-55E9-8075
BootIdentity bootIdentityOf(ChargerIdentity identity) noexcept
{
    return identity == ChargerIdentity::Confirmed
        ? BootIdentity::Identified
        : BootIdentity::NotIdentified;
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

// uses-cert: stamp GOLD B0D1-4770-550A-554B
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

// uses-cert: stamp GOLD 7E5B-D025-BFBF-648E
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

// uses-cert: stamp GOLD D228-DBFA-F36E-3EA2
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

// uses-cert: stamp GOLD 2C61-D483-2FD1-50FA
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

// uses-cert: stamp GOLD B390-060A-1DC5-050E
platform::PlatformStatus Bq25896::applySafeSettings(const ChargeLimit& limit)
{
    const FieldWrite current = FieldWrite::within(
        kRegChargeCurrent, kIchgMask, limit.ichgCode());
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
        status = io_.update(kSafeSysMinField);
    }
    return status;
}

// uses-cert: stamp GOLD D0B8-2D60-2A07-DC6B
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
