// uses-cert: stamp-file GOLD 50D8-C3EF-DCC6-AEDA
/// @file
/// Safe charge configuration of the BQ25896.
#include "power/bq25896.hpp"

#include <array>

#include "platform/board_constants.hpp"
#include "platform/bus_constants.hpp"
#include "power/bq25896_registers.hpp"

namespace power {

namespace {

/// Time limit of every transfer with the charger.
constexpr platform::I2cTiming kTiming{platform::kI2cDefaultTimeoutMs};

}  // namespace

// uses-cert: stamp GOLD 9EF1-A1AD-D9E9-236F
platform::PlatformResult<StartupReport> Bq25896::configureSafeCharge(
    const ChargeLimit& limit)
{
    const platform::PlatformStatus applied = applySafeSettings(limit);
    if (!applied.has_value()) {
        return std::unexpected(applied.error());
    }
    return readStartupReport();
}

// uses-cert: stamp GOLD 6BAF-253F-010A-B7DC
platform::PlatformResult<ChargerStatus> Bq25896::status()
{
    const auto state = readRegister(kRegStatus);
    if (!state.has_value()) {
        return std::unexpected(state.error());
    }
    const auto faults = readFaults();
    if (!faults.has_value()) {
        return std::unexpected(faults.error());
    }
    return decodeStatus(*state, *faults);
}

// uses-cert: stamp GOLD 69E9-F072-781B-A354
platform::PlatformStatus Bq25896::setCharge(ChargeEnable enable)
{
    const platform::PlatformStatus safe = enable == ChargeEnable::Enabled
        ? verifyChargeLimits()
        : platform::PlatformStatus{};
    const bool charge = safe.has_value() && enable == ChargeEnable::Enabled;
    const FieldWrite wanted{
        kRegPowerOnConfig, kChargeEnableBit,
        charge ? kChargeEnableBit : std::uint8_t{0}};
    platform::PlatformStatus kept = verifyField(wanted);
    if (!kept.has_value()) {
        kept = updateField(wanted);
    }
    return safe.has_value() ? kept : safe;
}

// uses-cert: stamp GOLD A56A-08BC-6440-097D
platform::PlatformResult<FaultReading> Bq25896::readFaults()
{
    const auto latched = readRegister(kRegFault);
    if (!latched.has_value()) {
        return std::unexpected(latched.error());
    }
    const auto current = readRegister(kRegFault);
    if (!current.has_value()) {
        return std::unexpected(current.error());
    }
    return FaultReading{*latched, *current};
}

// uses-cert: stamp GOLD 56F9-5708-966D-E6BB
platform::PlatformStatus Bq25896::applySafeSettings(const ChargeLimit& limit)
{
    const FieldWrite current{kRegChargeCurrent, kIchgMask, limit.ichgCode()};
    const FieldWrite idle{kRegPowerOnConfig, kChargeEnableBit, 0};
    platform::PlatformStatus status = updateField(current);
    if (status.has_value()) {
        status = updateField(idle);
    }
    if (status.has_value()) {
        status = updateField({kRegTimerControl, kWatchdogMask,
                              kWatchdogDisabledCode << kWatchdogShift});
    }
    if (status.has_value()) {
        status = verifyField(current);
    }
    if (status.has_value()) {
        status = verifyField(idle);
    }
    if (status.has_value()) {
        status = updateField({kRegPowerOnConfig, kSysMinMask,
                              kSafeSysMinCode << kSysMinShift});
    }
    return status;
}

// uses-cert: stamp GOLD 2DD9-45B1-FBD5-1FCD
platform::PlatformStatus Bq25896::verifyChargeLimits()
{
    const auto current = readRegister(kRegChargeCurrent);
    if (!current.has_value()) {
        return std::unexpected(current.error());
    }
    if ((*current & kIchgMask) > kMaxChargeCode) {
        return std::unexpected(platform::PlatformError::Driver);
    }
    return verifyField(
        {kRegTimerControl, kWatchdogMask,
         kWatchdogDisabledCode << kWatchdogShift});
}

// uses-cert: stamp GOLD 3388-7533-6D6D-E6AA
platform::PlatformStatus Bq25896::updateField(const FieldWrite& field)
{
    const auto old = readRegister(field.reg);
    if (!old.has_value()) {
        return std::unexpected(old.error());
    }
    const auto changed =
        static_cast<std::uint8_t>((*old & ~field.mask) | field.value);
    const platform::PlatformStatus sent = writeRegister(field.reg, changed);
    if (!sent.has_value()) {
        return sent;
    }
    return verifyField(field);
}

// uses-cert: stamp GOLD E7FA-3324-F801-7B6C
platform::PlatformStatus Bq25896::verifyField(const FieldWrite& field)
{
    const auto actual = readRegister(field.reg);
    if (!actual.has_value()) {
        return std::unexpected(actual.error());
    }
    if ((*actual & field.mask) != field.value) {
        return std::unexpected(platform::PlatformError::Driver);
    }
    return {};
}

// uses-cert: stamp GOLD 9136-1BF1-D1AE-8653
platform::PlatformResult<std::uint8_t> Bq25896::readRegister(std::uint8_t reg)
{
    const std::array<std::uint8_t, 1> request{reg};
    std::array<std::uint8_t, 1> reply{};
    const auto count = bus_.writeRead(
        {platform::kAddrBq25896, request, reply, kTiming});
    if (!count.has_value()) {
        return std::unexpected(count.error());
    }
    if (*count != reply.size()) {
        return std::unexpected(platform::PlatformError::Driver);
    }
    return reply.front();
}

// uses-cert: stamp GOLD A6CE-7BDB-01CF-EBEC
platform::PlatformStatus Bq25896::writeRegister(
    std::uint8_t reg, std::uint8_t value)
{
    const std::array<std::uint8_t, 2> data{reg, value};
    return bus_.write(platform::kAddrBq25896, data, kTiming);
}

// uses-cert: stamp GOLD 9113-4F28-6BD3-BDF3
platform::PlatformResult<StartupReport> Bq25896::readStartupReport()
{
    const auto faults = readRegister(kRegFault);
    if (!faults.has_value()) {
        return std::unexpected(faults.error());
    }
    const bool expired = (*faults & kWatchdogFaultBit) != 0;
    return StartupReport{expired, *faults};
}

}  // namespace power
