// uses-cert: stamp-file GOLD 25BE-4019-16A9-117D
/// @file
/// Reading of the MAX17048 fuel gauge and its diagnostic.
#include "power/max17048.hpp"

#include <limits>

#include "power/gauge_constants.hpp"
#include "power/max17048_registers.hpp"

namespace power {

namespace {

/// Cell voltage of a VCELL value, rounded down to whole millivolts. The
/// product needs 64 bits.
// uses-cert: stamp GOLD 52AE-75A4-EC2A-A5C1
core::Voltage<core::mV> cellVoltage(std::uint16_t raw) noexcept
{
    return core::Voltage<core::mV>{
        static_cast<core::mV::Rep>(raw * kVcellStepNv / kNvPerMv)};
}

}  // namespace

// uses-cert: stamp GOLD F2D7-4CBC-9436-5F40
platform::PlatformResult<GaugeReading> Max17048::read()
{
    const auto answer = io_.probe();
    if (answer.has_value()) {
        return readPresent();
    }
    if (answer.error() == platform::PlatformError::Nack) {
        return GaugeReading{GaugePresence::Absent, std::nullopt};
    }
    return std::unexpected(answer.error());
}

// uses-cert: stamp GOLD 0A5B-8095-80EB-D8CA
platform::PlatformResult<GaugeReading> Max17048::readPresent()
{
    const auto version = io_.read(kRegVersion);
    if (!version.has_value()) {
        return std::unexpected(version.error());
    }
    if ((version->value() & kVersionFamilyMask.value()) !=
        kVersionFamily.value()) {
        return std::unexpected(platform::PlatformError::WrongDevice);
    }
    return readLevel();
}

// uses-cert: stamp GOLD 90BD-F237-5893-C4CE
platform::PlatformResult<GaugeReading> Max17048::readLevel()
{
    const auto cell = io_.read(kRegVcell);
    if (!cell.has_value()) {
        return std::unexpected(cell.error());
    }
    const auto charge = io_.read(kRegSoc);
    if (!charge.has_value()) {
        return std::unexpected(charge.error());
    }
    const BatteryLevel level{cellVoltage(cell->value()),
                             StateOfCharge{charge->value()}};
    return GaugeReading{GaugePresence::Present, level};
}

// uses-cert: stamp GOLD 7CD1-7CC9-1A85-018B
platform::PlatformStatus Max17048::configure()
{
    const auto version = readPresent();
    if (!version.has_value()) {
        return std::unexpected(version.error());
    }
    platform::PlatformStatus done =
        io_.update(kRegConfig, kBoardConfigWord, kConfigCheckedMask);
    if (done.has_value()) {
        done = io_.update(kRegVoltageAlert, kBoardVoltageAlertWord,
                          GaugeWord{std::numeric_limits<
                              GaugeWord::Rep>::max()});
    }
    if (done.has_value()) {
        done = updateReset();
    }
    if (done.has_value()) {
        // Read back: RI must stay clear, or the gauge reset again.
        done = io_.update(kRegGaugeStatus, GaugeWord{0}, kStatusResetBit);
    }
    return done;
}

// uses-cert: stamp GOLD 86C4-BE1A-F699-35CE
platform::PlatformResult<GaugeFlags> Max17048::flags()
{
    const auto status = io_.read(kRegGaugeStatus);
    if (!status.has_value()) {
        return std::unexpected(status.error());
    }
    const auto config = io_.read(kRegConfig);
    if (!config.has_value()) {
        return std::unexpected(config.error());
    }
    return GaugeFlags{*status, *config};
}

// uses-cert: stamp GOLD 1047-E5A1-D87C-30F8
platform::PlatformStatus Max17048::clearAlerts(const GaugeFlags& found)
{
    const GaugeWord status{static_cast<GaugeWord::Rep>(
        found.status().value() & ~kStatusAlertMask.value())};
    const platform::PlatformStatus cleared =
        io_.write(kRegGaugeStatus, status);
    if (!cleared.has_value()) {
        return cleared;
    }
    const GaugeWord config{static_cast<GaugeWord::Rep>(
        found.config().value() & ~kConfigAlertBit.value())};
    return io_.update(kRegConfig, config, kConfigAlertBit);
}

// uses-cert: stamp GOLD A47E-3CDC-5D53-8073
platform::PlatformResult<ChargeRate> Max17048::rate()
{
    const auto raw = io_.read(kRegChargeRate);
    if (!raw.has_value()) {
        return std::unexpected(raw.error());
    }
    return ChargeRate{static_cast<ChargeRate::Rep>(raw->value())};
}

// uses-cert: stamp GOLD 6145-DF8F-C9AF-70C0
platform::PlatformStatus Max17048::updateReset()
{
    const auto old = io_.read(kRegReset);
    if (!old.has_value()) {
        return std::unexpected(old.error());
    }
    const GaugeWord wanted{static_cast<GaugeWord::Rep>(
        (old->value() & ~kResetWritableMask.value()) |
        kBoardResetWord.value())};
    return io_.update(kRegReset, wanted, kResetWritableMask);
}

// uses-cert: stamp GOLD 86E6-0F22-4AA5-B9AD
GaugeFault diagFault(
    const platform::PlatformResult<GaugeReading>& reading) noexcept
{
    if (!reading.has_value()) {
        return reading.error() == platform::PlatformError::WrongDevice
            ? GaugeFault::NotAGauge
            : GaugeFault::BusError;
    }
    return reading->presence == GaugePresence::Absent ? GaugeFault::Absent
                                                      : GaugeFault::None;
}

}  // namespace power
