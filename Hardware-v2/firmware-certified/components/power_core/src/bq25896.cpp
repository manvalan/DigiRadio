// uses-cert: stamp-file GOLD 96A0-42C0-B028-F2F8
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

// uses-cert: stamp GOLD 80E1-E746-8191-F147
platform::PlatformResult<StartupReport> Bq25896::configureSafeCharge(
    const ChargeLimit& limit)
{
    const platform::PlatformStatus applied = applySafeSettings(limit);
    if (!applied.has_value()) {
        return std::unexpected(applied.error());
    }
    return readStartupReport();
}

// uses-cert: stamp GOLD 6D27-089A-5A2A-B124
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

// uses-cert: stamp GOLD 1A6B-66C2-D1B3-59BA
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
    return FaultReading{FaultSet{*latched}, FaultSet{*current}};
}

// uses-cert: stamp GOLD 4EAF-5321-AD18-9676
platform::PlatformStatus Bq25896::applySafeSettings(const ChargeLimit& limit)
{
    const FieldWrite current = FieldWrite::within(
        kRegChargeCurrent, kIchgMask, limit.ichgCode());
    platform::PlatformStatus status = updateField(current);
    if (status.has_value()) {
        status = updateField(FieldWrite::within(
            kRegTimerControl, kWatchdogMask,
            ChargerByte{kWatchdogDisabledCode << kWatchdogShift}));
    }
    if (status.has_value()) {
        status = verifyField(current);
    }
    if (status.has_value()) {
        status = updateField(FieldWrite::within(
            kRegPowerOnConfig, kSysMinMask,
            ChargerByte{kSafeSysMinCode << kSysMinShift}));
    }
    return status;
}

// uses-cert: stamp GOLD 62C9-4B14-7D73-9BA1
platform::PlatformStatus Bq25896::updateField(const FieldWrite& field)
{
    const auto old = readRegister(field.reg());
    if (!old.has_value()) {
        return std::unexpected(old.error());
    }
    const auto changed = static_cast<std::uint8_t>(
        (old->value() & ~field.mask().value()) | field.content().value());
    const platform::PlatformStatus sent =
        writeRegister(field.reg(), ChargerByte{changed});
    if (!sent.has_value()) {
        return sent;
    }
    return verifyField(field);
}

// uses-cert: stamp GOLD 5A1B-4964-1876-F5D3
platform::PlatformStatus Bq25896::verifyField(const FieldWrite& field)
{
    const auto actual = readRegister(field.reg());
    if (!actual.has_value()) {
        return std::unexpected(actual.error());
    }
    if ((actual->value() & field.mask().value()) != field.content().value()) {
        return std::unexpected(platform::PlatformError::Driver);
    }
    return {};
}

// uses-cert: stamp GOLD 2404-711E-2515-F148
platform::PlatformResult<ChargerByte> Bq25896::readRegister(
    ChargerRegister reg)
{
    const std::array<std::uint8_t, 1> request{reg.value()};
    std::array<std::uint8_t, 1> reply{};
    const auto count = bus_.writeRead(
        {platform::kAddrBq25896, request, reply, kTimeout});
    if (!count.has_value()) {
        return std::unexpected(count.error());
    }
    if (*count != platform::byteCount(reply.size())) {
        return std::unexpected(platform::PlatformError::Driver);
    }
    return ChargerByte{reply.front()};
}

// uses-cert: stamp GOLD C9D2-5F0E-B5D0-A2A8
platform::PlatformStatus Bq25896::writeRegister(
    ChargerRegister reg, ChargerByte value)
{
    const std::array<std::uint8_t, 2> data{reg.value(), value.value()};
    return bus_.write(platform::kAddrBq25896, data, kTimeout);
}

// uses-cert: stamp GOLD 0648-A51A-0AD1-DD64
platform::PlatformResult<StartupReport> Bq25896::readStartupReport()
{
    const auto faults = readRegister(kRegFault);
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
