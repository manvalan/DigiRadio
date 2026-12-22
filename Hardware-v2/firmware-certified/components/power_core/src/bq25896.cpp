// uses-cert: stamp-file GOLD 32DC-BCF9-A6ED-2276
/// @file
/// Safe charge configuration of the BQ25896.
#include "power/bq25896.hpp"

#include <array>

#include "platform/board_constants.hpp"
#include "platform/byte_count.hpp"
#include "platform/bus_constants.hpp"
#include "power/bq25896_registers.hpp"

namespace power {

namespace {

/// Time limit of every transfer with the charger.
constexpr platform::I2cTimeout kTimeout = platform::kI2cDefaultTimeout;

}  // namespace

// uses-cert: stamp GOLD 29BD-0158-E117-B7ED
platform::PlatformResult<StartupReport> Bq25896::configureSafeCharge(
    const ChargeLimit& limit)
{
    const platform::PlatformStatus applied = applySafeSettings(limit);
    if (!applied.has_value()) {
        return std::unexpected(applied.error());
    }
    return readStartupReport();
}

// uses-cert: stamp GOLD 1AFB-6D6C-6131-754E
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

// uses-cert: stamp GOLD 995E-8C6F-7295-EF3D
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

// uses-cert: stamp GOLD 0867-A1F5-4DA9-C435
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

// uses-cert: stamp GOLD 3ACB-4629-42FA-EA01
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

// uses-cert: stamp GOLD 81AF-9D48-B81C-7DBF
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

// uses-cert: stamp GOLD 4A4F-CD52-085B-8BEA
platform::PlatformResult<std::uint8_t> Bq25896::readRegister(std::uint8_t reg)
{
    const std::array<std::uint8_t, 1> request{reg};
    std::array<std::uint8_t, 1> reply{};
    const auto count = bus_.writeRead(
        {platform::kAddrBq25896, request, reply, kTimeout});
    if (!count.has_value()) {
        return std::unexpected(count.error());
    }
    if (*count != platform::byteCount(reply.size())) {
        return std::unexpected(platform::PlatformError::Driver);
    }
    return reply.front();
}

// uses-cert: stamp GOLD F9D0-2B78-4770-8A7C
platform::PlatformStatus Bq25896::writeRegister(
    std::uint8_t reg, std::uint8_t value)
{
    const std::array<std::uint8_t, 2> data{reg, value};
    return bus_.write(platform::kAddrBq25896, data, kTimeout);
}

// uses-cert: stamp GOLD 26F1-7337-24F8-7FE5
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
