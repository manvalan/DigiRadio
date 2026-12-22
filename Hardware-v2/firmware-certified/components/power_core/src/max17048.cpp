// uses-cert: stamp-file GOLD DA3A-4D6E-E437-017E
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

/// Millivolts of a VCELL value, rounded down. The product needs 64 bits.
// uses-cert: stamp GOLD D94E-3489-69EC-6978
std::uint32_t cellMillivolts(std::uint16_t raw) noexcept
{
    return static_cast<std::uint32_t>(raw * kVcellStepNv / kNvPerMv);
}

}  // namespace

// uses-cert: stamp GOLD 851E-0EDF-D116-4D3A
platform::PlatformResult<GaugeReading> Max17048::read()
{
    const auto answer = bus_.probe(platform::kAddrMax17048, kTimeout);
    if (answer.has_value()) {
        return readPresent();
    }
    if (answer.error() == platform::PlatformError::Nack) {
        return GaugeReading{GaugeState::Absent, {}};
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

// uses-cert: stamp GOLD DB4D-E8B1-3C57-49C4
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
    return GaugeReading{GaugeState::Present,
                        {cellMillivolts(*cell), *charge}};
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
