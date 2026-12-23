// uses-cert: stamp-file GOLD 0EA2-3F98-F650-E158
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

/// One single conversion asked, the continuous one off.
constexpr FieldWrite kSingleConversion = FieldWrite::within(
    kRegAdcControl,
    ChargerByte{static_cast<std::uint8_t>(
        kConvStartBit.value() | kConvRateBit.value())},
    kConvStartBit);

/// The lowest system voltage of the board.
constexpr FieldWrite kSafeSysMinField = FieldWrite::within(
    kRegPowerOnConfig, kSysMinMask,
    ChargerByte{kSafeSysMinCode << kSysMinShift});

}  // namespace

// uses-cert: stamp GOLD BBC0-7CC5-4F3E-05DF
platform::PlatformResult<StartupReport> Bq25896::configureSafeCharge(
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

// uses-cert: stamp GOLD 51FC-CD4E-850E-3963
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

// uses-cert: stamp GOLD C3C9-53FA-DEAD-6679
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

// uses-cert: stamp GOLD F514-A0A8-04C8-37E1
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

// uses-cert: stamp GOLD C4A0-F794-6B2E-57A7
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

// uses-cert: stamp GOLD 3378-6C97-6A44-89AC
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

// uses-cert: stamp GOLD 9684-35B3-0755-4E09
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

// uses-cert: stamp GOLD 1DDA-55AE-5504-75F5
platform::PlatformStatus Bq25896::startConversion()
{
    return io_.update(kSingleConversion);
}

platform::PlatformResult<std::optional<ChargerMeasurements>>
// uses-cert: stamp GOLD 8AE8-D8B8-C53D-C7E7
Bq25896::measurements()
{
    const auto control = io_.read(kRegAdcControl);
    if (!control.has_value()) {
        return std::unexpected(control.error());
    }
    if ((control->value() & kConvStartBit.value()) != 0) {
        return std::nullopt;
    }
    const auto bytes = readAdc();
    if (!bytes.has_value()) {
        return std::unexpected(bytes.error());
    }
    return decodeMeasurements(*bytes);
}

// uses-cert: stamp GOLD 15F1-DC1C-CAD8-CF89
platform::PlatformResult<VbusPresence> Bq25896::vbus()
{
    const auto input = io_.read(kRegInputAdc);
    if (!input.has_value()) {
        return std::unexpected(input.error());
    }
    return (input->value() & kVbusGoodBit.value()) != 0
        ? VbusPresence::Present
        : VbusPresence::Absent;
}

// uses-cert: stamp GOLD 4BE9-690E-52C8-DF35
platform::PlatformResult<AdcBytes> Bq25896::readAdc()
{
    constexpr std::array registers{
        kRegBatteryAdc, kRegSystemAdc, kRegInputAdc, kRegCurrentAdc};
    AdcBytes bytes{ChargerByte{0}, ChargerByte{0}, ChargerByte{0},
                   ChargerByte{0}};
    auto next = bytes.begin();
    for (const ChargerRegister reg : registers) {
        const auto read = io_.read(reg);
        if (!read.has_value()) {
            return std::unexpected(read.error());
        }
        *next = *read;
        ++next;
    }
    return bytes;
}

}  // namespace power
