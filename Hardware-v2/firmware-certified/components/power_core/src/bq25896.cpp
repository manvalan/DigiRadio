// uses-cert: stamp-file GOLD 5D44-2CBF-5D0A-89B6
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

// uses-cert: stamp GOLD 8A47-770C-DD58-AA10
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
    (void)updateField({kRegPowerOnConfig, kChargeEnableBit, 0});
    return std::unexpected(applied.error());
}

// uses-cert: stamp GOLD B134-5AFD-79F6-6DD9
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

// uses-cert: stamp GOLD 0043-8A53-9344-BF51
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

// uses-cert: stamp GOLD FB36-A287-6218-EAAA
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

// uses-cert: stamp GOLD A9E8-4B89-CA58-BC5C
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

// uses-cert: stamp GOLD D4F6-6FFB-C41E-F75E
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

// uses-cert: stamp GOLD E882-B85B-9BBA-B4FB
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

// uses-cert: stamp GOLD DDA2-B3A8-B0B3-80F8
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

// uses-cert: stamp GOLD 25F3-05A6-13A8-63A6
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

// uses-cert: stamp GOLD 090E-FA4C-D3A6-8A47
platform::PlatformStatus Bq25896::writeRegister(
    std::uint8_t reg, std::uint8_t value)
{
    const std::array<std::uint8_t, 2> data{reg, value};
    return bus_.write(platform::kAddrBq25896, data, kTiming);
}

// uses-cert: stamp GOLD 7EE5-B9E0-23FC-7AB0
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
