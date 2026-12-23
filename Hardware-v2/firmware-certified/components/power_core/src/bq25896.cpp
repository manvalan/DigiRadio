// uses-cert: stamp-file GOLD FF62-E8F7-9223-F46B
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

/// What the identity says about the start that has just ended.
// uses-cert: stamp GOLD C43F-E4E0-55E9-8075
BootIdentity bootIdentityOf(ChargerIdentity identity) noexcept
{
    return identity == ChargerIdentity::Confirmed
        ? BootIdentity::Identified
        : BootIdentity::NotIdentified;
}

/// Reads REG0E, REG0F, REG11 and REG12, in this order.
// uses-cert: stamp GOLD EC67-2324-843F-D1EB
platform::PlatformResult<AdcBytes> readAdc(Bq25896Io& io)
{
    constexpr std::array registers{
        kRegBatteryAdc, kRegSystemAdc, kRegInputAdc, kRegCurrentAdc};
    AdcBytes bytes{ChargerByte{0}, ChargerByte{0}, ChargerByte{0},
                   ChargerByte{0}};
    auto next = bytes.begin();
    for (const ChargerRegister reg : registers) {
        const auto read = io.read(reg);
        if (!read.has_value()) {
            return std::unexpected(read.error());
        }
        *next = *read;
        ++next;
    }
    return bytes;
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

// uses-cert: stamp GOLD 2CA5-FF62-0200-00DD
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

// uses-cert: stamp GOLD E08F-41CF-4F40-F928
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

// uses-cert: stamp GOLD AB9B-EE55-B7E1-7590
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

// uses-cert: stamp GOLD A656-B997-F5A2-02B3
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

// uses-cert: stamp GOLD 74C9-364E-9FAB-7041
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

// uses-cert: stamp GOLD 944E-9B87-24A7-5DAD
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

// uses-cert: stamp GOLD 2095-69FB-FCB6-9A8D
platform::PlatformStatus Bq25896::startConversion()
{
    return io_.update(kSingleConversion);
}

platform::PlatformResult<std::optional<ChargerMeasurements>>
// uses-cert: stamp GOLD 1851-CD2E-4E11-7C2E
Bq25896::measurements()
{
    const auto control = io_.read(kRegAdcControl);
    if (!control.has_value()) {
        return std::unexpected(control.error());
    }
    if ((control->value() & kConvStartBit.value()) != 0) {
        return std::nullopt;
    }
    const auto bytes = readAdc(io_);
    if (!bytes.has_value()) {
        return std::unexpected(bytes.error());
    }
    return decodeMeasurements(*bytes);
}

// uses-cert: stamp GOLD 9201-E73B-2DC6-4689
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

}  // namespace power
