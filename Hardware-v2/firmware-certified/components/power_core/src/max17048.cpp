// uses-cert: stamp-file GOLD 11FF-7816-6CD3-F2AB
/// @file
/// Reading of the MAX17048 fuel gauge and its diagnostic.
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

// uses-cert: stamp GOLD 0826-26B8-8867-0DFE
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

// uses-cert: stamp GOLD 790F-2A2E-F249-CD6F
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

// uses-cert: stamp GOLD 0B65-9E11-1557-A184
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
