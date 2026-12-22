// uses-cert: stamp-file GOLD 959D-F56F-D14A-0606
/// @file
/// Reading of the MAX17048 fuel gauge and its diagnostic verdict.
#include "power/max17048.hpp"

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

// uses-cert: stamp GOLD 88B0-09EA-CD0E-18F5
platform::PlatformResult<GaugeReading> Max17048::read()
{
    const auto answer = io_.probe();
    if (answer.has_value()) {
        return readPresent();
    }
    if (answer.error() == platform::PlatformError::Nack) {
        return GaugeReading{GaugeState::Absent, std::nullopt};
    }
    return std::unexpected(answer.error());
}

// uses-cert: stamp GOLD 1053-B4D0-F236-5D10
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

// uses-cert: stamp GOLD 0A40-3CC2-7141-67EF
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
    return GaugeReading{GaugeState::Present, level};
}

// uses-cert: stamp GOLD 5FF5-EAEF-24A1-00AC
GaugeVerdict diagVerdict(
    const platform::PlatformResult<GaugeReading>& reading) noexcept
{
    if (!reading.has_value()) {
        const bool stranger =
            reading.error() == platform::PlatformError::WrongDevice;
        return {Verdict::Fail,
                stranger ? GaugeReason::NotAGauge : GaugeReason::BusError};
    }
    if (reading->state == GaugeState::Absent) {
        return {Verdict::Fail, GaugeReason::Absent};
    }
    return {Verdict::Pass, GaugeReason::None};
}

}  // namespace power
