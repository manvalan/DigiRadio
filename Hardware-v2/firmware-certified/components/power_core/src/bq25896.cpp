// uses-cert: stamp-file GOLD 1AB5-874F-CD92-0745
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

}  // namespace

// uses-cert: stamp GOLD 7E77-0B0A-20F9-29F6
platform::PlatformResult<StartupReport> Bq25896::configureSafeCharge(
    const ChargeLimit& limit)
{
    const platform::PlatformStatus applied = applySafeSettings(limit);
    if (!applied.has_value()) {
        return std::unexpected(applied.error());
    }
    return readStartupReport();
}

// uses-cert: stamp GOLD 6637-ED93-CB62-EB38
platform::PlatformResult<ChargerStatus> Bq25896::status()
{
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

// uses-cert: stamp GOLD 22BF-C3EF-7255-D68A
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

// uses-cert: stamp GOLD 5287-F4A9-7BDE-9B15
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

// uses-cert: stamp GOLD 6007-B159-47AE-F860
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

// uses-cert: stamp GOLD 7D48-FDB5-E761-C5FE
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

// uses-cert: stamp GOLD 8008-B660-7616-5C87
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
