// uses-cert: stamp-file GOLD F191-6238-3B74-F851
/// @file
/// Safe charge configuration of the BQ25896.
#include "power/bq25896.hpp"

#include "power/bq25896_registers.hpp"

namespace power {

// uses-cert: stamp GOLD B00B-0EB6-55AB-3FBC
platform::PlatformResult<StartupReport> Bq25896::configureSafeCharge(
    const ChargeLimit& limit)
{
    const platform::PlatformStatus applied = applySafeSettings(limit);
    if (!applied.has_value()) {
        return std::unexpected(applied.error());
    }
    return readStartupReport();
}

// uses-cert: stamp GOLD 0677-53BF-D95A-C1AE
platform::PlatformResult<ChargerStatus> Bq25896::status()
{
    const auto state = io_.read(kRegStatus);
    if (!state.has_value()) {
        return std::unexpected(state.error());
    }
    const auto faults = readFaults();
    if (!faults.has_value()) {
        return std::unexpected(faults.error());
    }
    return decodeStatus(*state, *faults);
}

// uses-cert: stamp GOLD C6A0-3FEA-DC6B-932A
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

// uses-cert: stamp GOLD 8B5E-6B45-06C1-8B8B
platform::PlatformStatus Bq25896::applySafeSettings(const ChargeLimit& limit)
{
    const FieldWrite current = FieldWrite::within(
        kRegChargeCurrent, kIchgMask, limit.ichgCode());
    platform::PlatformStatus status = io_.update(current);
    if (status.has_value()) {
        status = io_.update(FieldWrite::within(
            kRegTimerControl, kWatchdogMask,
            ChargerByte{kWatchdogDisabledCode << kWatchdogShift}));
    }
    if (status.has_value()) {
        status = io_.verify(current);
    }
    if (status.has_value()) {
        status = io_.update(FieldWrite::within(
            kRegPowerOnConfig, kSysMinMask,
            ChargerByte{kSafeSysMinCode << kSysMinShift}));
    }
    return status;
}

// uses-cert: stamp GOLD DECB-C69C-7F19-114D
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
