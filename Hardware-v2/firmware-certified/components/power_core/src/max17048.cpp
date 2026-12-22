// uses-cert: stamp-file GOLD 0E2C-E318-20E8-7626
/// @file
/// Reading of the MAX17048 fuel gauge and its diagnostic verdict.
#include "power/max17048.hpp"

#include <array>

#include "platform/board_constants.hpp"
#include "platform/byte_count.hpp"
#include "platform/bus_constants.hpp"
#include "power/max17048_registers.hpp"

namespace power {

namespace {

/// Time limit of every transfer with the gauge.
constexpr platform::I2cTimeout kTimeout = platform::kI2cDefaultTimeout;

/// Cell voltage of a VCELL value, rounded down to whole millivolts. The
/// product needs 64 bits.
// uses-cert: stamp GOLD 52AE-75A4-EC2A-A5C1
core::Voltage<core::mV> cellVoltage(std::uint16_t raw) noexcept
{
    return core::Voltage<core::mV>{
        static_cast<core::mV::Rep>(raw * kVcellStepNv / kNvPerMv)};
}

}  // namespace

// uses-cert: stamp GOLD 5816-72FA-DC1F-1F5D
platform::PlatformResult<GaugeReading> Max17048::read()
{
    const auto answer = bus_.probe(platform::kAddrMax17048, kTimeout);
    if (answer.has_value()) {
        return readPresent();
    }
    if (answer.error() == platform::PlatformError::Nack) {
        return GaugeReading{GaugeState::Absent, std::nullopt};
    }
    return std::unexpected(answer.error());
}

// uses-cert: stamp GOLD D02C-F5FB-7F72-60F8
platform::PlatformResult<GaugeReading> Max17048::readPresent()
{
    const auto version = readWord(kRegVersion);
    if (!version.has_value()) {
        return std::unexpected(version.error());
    }
    if ((*version & kVersionFamilyMask) != kVersionFamily) {
        return std::unexpected(platform::PlatformError::WrongDevice);
    }
    return readLevel();
}

// uses-cert: stamp GOLD 2A32-7EF7-712A-4E32
platform::PlatformResult<GaugeReading> Max17048::readLevel()
{
    const auto cell = readWord(kRegVcell);
    if (!cell.has_value()) {
        return std::unexpected(cell.error());
    }
    const auto charge = readWord(kRegSoc);
    if (!charge.has_value()) {
        return std::unexpected(charge.error());
    }
    const BatteryLevel level{cellVoltage(*cell), StateOfCharge{*charge}};
    return GaugeReading{GaugeState::Present, level};
}

// uses-cert: stamp GOLD 9224-1076-E68C-B758
platform::PlatformResult<std::uint16_t> Max17048::readWord(std::uint8_t reg)
{
    const std::array<std::uint8_t, 1> request{reg};
    std::array<std::uint8_t, kGaugeWordBytes> reply{};
    const auto count = bus_.writeRead(
        {platform::kAddrMax17048, request, reply, kTimeout});
    if (!count.has_value()) {
        return std::unexpected(count.error());
    }
    if (*count != platform::byteCount(reply.size())) {
        return std::unexpected(platform::PlatformError::Driver);
    }
    return static_cast<std::uint16_t>(
        (reply.front() << kGaugeHighByteShift) | reply.back());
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
