// uses-cert: stamp-file GOLD F798-90E8-8B43-280C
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

// uses-cert: stamp GOLD 25DB-E6AC-65F4-F41F
platform::PlatformResult<StartupReport> Bq25896::configureSafeCharge(
    const ChargeLimit& limit)
{
    const platform::PlatformStatus applied = applySafeSettings(limit);
    if (!applied.has_value()) {
        return std::unexpected(applied.error());
    }
    return readStartupReport();
}

// uses-cert: stamp GOLD 91CC-48A5-2BF9-3617
platform::PlatformResult<ChargerStatus> Bq25896::status()
{
    const auto state = readRegister(kRegStatus);
    if (!state.has_value()) {
        return std::unexpected(state.error());
    }
    if ((*state & kStatusFixedOneBit) == 0) {
        return std::unexpected(platform::PlatformError::Driver);
    }
    const auto faults = readFaults();
    if (!faults.has_value()) {
        return std::unexpected(faults.error());
    }
    return decodeStatus(*state, *faults);
}

// uses-cert: stamp GOLD F3C4-6715-911E-C2E4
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

// uses-cert: stamp GOLD 34C2-6916-1B3C-8E44
platform::PlatformStatus Bq25896::applySafeSettings(const ChargeLimit& limit)
{
    const FieldWrite current{kRegChargeCurrent, kIchgMask, limit.ichgCode()};
    platform::PlatformStatus status = updateField(current);
    if (status.has_value()) {
        status = updateField({kRegTimerControl, kWatchdogMask,
                              kWatchdogDisabledCode << kWatchdogShift});
    }
    if (status.has_value()) {
        status = verifyField(current);
    }
    if (status.has_value()) {
        status = updateField({kRegPowerOnConfig, kSysMinMask,
                              kSafeSysMinCode << kSysMinShift});
    }
    return status;
}

// uses-cert: stamp GOLD D616-99EA-7E30-83EE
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

// uses-cert: stamp GOLD B0D8-8644-39EF-7CD6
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

// uses-cert: stamp GOLD 7E56-93F5-EC46-4487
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

// uses-cert: stamp GOLD 8C76-4D34-475C-0AA5
platform::PlatformStatus Bq25896::writeRegister(
    std::uint8_t reg, std::uint8_t value)
{
    const std::array<std::uint8_t, 2> data{reg, value};
    return bus_.write(platform::kAddrBq25896, data, kTiming);
}

// uses-cert: stamp GOLD 8D79-5CDA-723D-1B10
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
