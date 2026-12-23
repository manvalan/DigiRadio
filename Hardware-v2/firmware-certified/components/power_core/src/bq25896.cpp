// uses-cert: stamp-file GOLD C2D5-A640-F188-E294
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

}  // namespace

// uses-cert: stamp GOLD 9FFB-26C8-10D1-E37D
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

// uses-cert: stamp GOLD B51C-EFC9-61AD-4F9D
platform::PlatformResult<StartupReport> Bq25896::applySafeCharge(
    const ChargeLimit& limit)
{
    platform::PlatformStatus applied = applySafeSettings(limit);
    if (applied.has_value()) {
        const auto report = readStartupReport();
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

// uses-cert: stamp GOLD 43D3-C778-1E9D-D958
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
    const auto faults = readFaults();
    if (!faults.has_value()) {
        return std::unexpected(faults.error());
    }
    return decodeStatus(*state, *faults);
}

// uses-cert: stamp GOLD 32E9-3D13-E9F2-C5E0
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

// uses-cert: stamp GOLD E56F-ADA9-21A3-7EF7
platform::PlatformResult<FaultReading> Bq25896::readFaults()
{
    const auto latched = io_.read(kRegFault);
    if (!latched.has_value()) {
        return std::unexpected(latched.error());
    }
    const auto current = io_.read(kRegFault);
    if (!current.has_value()) {
        return std::unexpected(current.error());
    }
    return FaultReading{FaultSet{*latched}, FaultSet{*current}};
}

// uses-cert: stamp GOLD BFC2-C79F-B511-0157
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

// uses-cert: stamp GOLD 00A8-58D6-1713-3C24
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

// uses-cert: stamp GOLD 8015-D666-6D25-FE18
platform::PlatformResult<StartupReport> Bq25896::readStartupReport()
{
    const auto faults = io_.read(kRegFault);
    if (!faults.has_value()) {
        return std::unexpected(faults.error());
    }
    const FaultSet latched{*faults};
    const WatchdogHistory watchdog = latched.watchdog() == FaultState::Raised
        ? WatchdogHistory::Expired
        : WatchdogHistory::NotExpired;
    return StartupReport{watchdog, latched};
}

}  // namespace power
